#include "PluginProcessor.h"
#include "PluginEditor.h"

using APF = juce::AudioParameterFloat;
using PID = juce::ParameterID;

juce::AudioProcessorValueTreeState::ParameterLayout CrushProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto f01 = [&] (const char* id, const char* name, float def)
    { p.push_back (std::make_unique<APF> (PID { id, 1 }, name, 0.0f, 1.0f, def)); };

    // CRUSH
    f01 ("crush", "Crush", 0.0f);
    f01 ("crushMix", "Mix", 1.0f);
    p.push_back (std::make_unique<APF> (PID { "out", 1 }, "Out",
                 juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));
    // TUNE
    p.push_back (std::make_unique<juce::AudioParameterChoice> (PID { "key", 1 }, "Key",
                 juce::StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (PID { "scale", 1 }, "Scale",
                 juce::StringArray { "Major", "Minor", "Minor Pent", "Chromatic" }, 1));
    f01 ("speed", "Retune Speed", 0.1f);
    f01 ("tuneAmt", "Amount", 0.0f);
    // HEXD
    f01 ("hex", "Hex", 0.0f);
    p.push_back (std::make_unique<APF> (PID { "hexPitch", 1 }, "Pitch Up",
                 juce::NormalisableRange<float> (0.0f, 12.0f, 0.01f), 0.0f));
    f01 ("hexDet", "Detune", 0.0f);
    f01 ("hexVerb", "Reverb", 0.0f);

    return { p.begin(), p.end() };
}

CrushProcessor::CrushProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    crushP    = apvts.getRawParameterValue ("crush");
    mixP      = apvts.getRawParameterValue ("crushMix");
    outP      = apvts.getRawParameterValue ("out");
    keyP      = apvts.getRawParameterValue ("key");
    scaleP    = apvts.getRawParameterValue ("scale");
    speedP    = apvts.getRawParameterValue ("speed");
    tuneAmtP  = apvts.getRawParameterValue ("tuneAmt");
    hexP      = apvts.getRawParameterValue ("hex");
    hexPitchP = apvts.getRawParameterValue ("hexPitch");
    hexDetP   = apvts.getRawParameterValue ("hexDet");
    hexVerbP  = apvts.getRawParameterValue ("hexVerb");
}

bool CrushProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != l.getMainInputChannelSet()) return false;
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void CrushProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    for (auto& c : ch) { c = Chan(); c.tune.prepare (sr); c.hex.prepare (sr); }
    ring.assign (4096, 0.0f);
    frame.assign (2048 + 1024, 0.0f);
    diff.assign (1100, 0.0f);
    ringPos = hopCount = 0;
    corr = 0.0f; ratioTgt = ratioCur = 1.0f; env = 0.0f; lfo = 0.0f;

    juce::Reverb::Parameters rp;
    rp.roomSize = 0.92f; rp.damping = 0.3f; rp.wetLevel = 1.0f; rp.dryLevel = 0.0f; rp.width = 1.0f;
    reverb.setParameters (rp);
    reverb.setSampleRate (sr);
    reverb.reset();
    wet.setSize (2, juce::jmax (1, samplesPerBlock));
}

// Detection de hauteur (algorithme YIN). Renvoie la frequence en Hz, ou -1 si pas de voix.
float CrushProcessor::detectPitch()
{
    const int W = 1024;
    const int tauMax = juce::jmin ((int) (sr / 70.0), 1024);
    const int tauMin = juce::jmax (2, (int) (sr / 1000.0));
    const int n = W + tauMax;

    for (int i = 0; i < n; ++i)
        frame[(size_t) i] = ring[(size_t) ((ringPos - n + i) & 4095)];

    float energy = 0.0f;
    for (int j = 0; j < W; ++j) energy += frame[(size_t) j] * frame[(size_t) j];
    if (energy < 1.0e-4f) return -1.0f;

    diff[0] = 0.0f;
    for (int tau = 1; tau <= tauMax; ++tau)
    {
        float s = 0.0f;
        for (int j = 0; j < W; ++j)
        {
            float d = frame[(size_t) j] - frame[(size_t) (j + tau)];
            s += d * d;
        }
        diff[(size_t) tau] = s;
    }

    // normalisation cumulative
    float run = 0.0f;
    diff[0] = 1.0f;
    for (int tau = 1; tau <= tauMax; ++tau)
    {
        run += diff[(size_t) tau];
        diff[(size_t) tau] = run > 0.0f ? diff[(size_t) tau] * (float) tau / run : 1.0f;
    }

    int best = -1;
    for (int tau = tauMin; tau < tauMax; ++tau)
    {
        if (diff[(size_t) tau] < 0.15f)
        {
            while (tau + 1 < tauMax && diff[(size_t) (tau + 1)] < diff[(size_t) tau]) ++tau;
            best = tau;
            break;
        }
    }
    if (best < 1) return -1.0f;

    float a = diff[(size_t) (best - 1)], b = diff[(size_t) best], c = diff[(size_t) (best + 1)];
    float denom = a - 2.0f * b + c;
    float shift = std::abs (denom) > 1.0e-9f ? 0.5f * (a - c) / denom : 0.0f;
    float tauF = (float) best + juce::jlimit (-1.0f, 1.0f, shift);
    return (float) sr / tauF;
}

void CrushProcessor::updateTune()
{
    static const bool scales[4][12] = {
        { 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1 },  // Major
        { 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0 },  // Minor
        { 1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0 },  // Minor Pent
        { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }   // Chromatic
    };

    float f = detectPitch();
    bool voiced = f > 0.0f;
    float target = 0.0f;

    if (voiced)
    {
        float m = 69.0f + 12.0f * std::log2 (f / 440.0f);
        int key = (int) keyP->load();
        int sc = juce::jlimit (0, 3, (int) scaleP->load());
        int base = (int) std::round (m);
        float best = 1.0e9f; int bn = base;
        for (int k = -4; k <= 4; ++k)
        {
            int nn = base + k;
            int pc = (((nn - key) % 12) + 12) % 12;
            if (scales[sc][pc])
            {
                float dd = std::abs ((float) nn - m);
                if (dd < best) { best = dd; bn = nn; }
            }
        }
        target = juce::jlimit (-12.0f, 12.0f, (float) bn - m);
    }

    float sp = speedP->load();
    float tau = sp * sp * 0.5f;
    float alpha = tau < 1.0e-3f ? 0.0f : std::exp (-512.0f / ((float) sr * tau));

    if (voiced) corr = alpha * corr + (1.0f - alpha) * target;
    else        corr *= 0.9f;

    ratioTgt = std::pow (2.0f, corr * tuneAmt / 12.0f);
}

void CrushProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (2, buffer.getNumChannels());
    if (nch < 1) return;

    float* d[2] = { buffer.getWritePointer (0), nch > 1 ? buffer.getWritePointer (1) : nullptr };

    const float crush = crushP->load(), mix = mixP->load();
    const float outG = juce::Decibels::decibelsToGain (outP->load());
    tuneAmt = tuneAmtP->load();
    const float hex = hexP->load(), hPitch = hexPitchP->load(), hDet = hexDetP->load(), hVerb = hexVerbP->load();

    const bool tuneOn  = tuneAmt > 0.001f;
    const bool crushOn = crush > 0.001f;
    const bool hexOn   = hex > 0.001f;
    if (! tuneOn) { ratioTgt = ratioCur = 1.0f; corr = 0.0f; }

    // Crush
    const float levels = std::pow (2.0f, (16.0f - 12.0f * crush) - 1.0f);
    const int holdN = 1 + (int) (crush * crush * 14.0f);
    const float drive = juce::Decibels::decibelsToGain (crush * 34.0f);
    const float makeupDb = 12.0f * crush;
    const float hpA = std::exp (-juce::MathConstants<float>::twoPi * 120.0f / (float) sr);
    const float atk = std::exp (-1.0f / (0.001f * (float) sr));
    const float rel = std::exp (-1.0f / (0.08f * (float) sr));

    // HexD
    const float hLevels = std::pow (2.0f, (12.0f - 9.0f * hex) - 1.0f);
    const int hHold = 1 + (int) (hex * hex * 28.0f);
    const float hDrive = 1.0f + hex * 2.5f;
    const float hBase = std::pow (2.0f, hPitch / 12.0f);
    const bool hexShift = hPitch > 0.01f || hDet > 0.01f;
    const float lfoInc = juce::MathConstants<float>::twoPi * 0.8f / (float) sr;

    for (int i = 0; i < n; ++i)
    {
        float x[2] = { d[0][i], nch > 1 ? d[1][i] : 0.0f };

        if (tuneOn)
        {
            float mono = nch > 1 ? 0.5f * (x[0] + x[1]) : x[0];
            ring[(size_t) ringPos] = mono;
            ringPos = (ringPos + 1) & 4095;
            if (++hopCount >= 512) { hopCount = 0; updateTune(); }
            ratioCur += (ratioTgt - ratioCur) * 0.002f;
            for (int c = 0; c < nch; ++c) x[c] = ch[c].tune.process (x[c], ratioCur);
        }

        if (crushOn)
        {
            float y[2] = { 0, 0 };
            float lvl = 0.0f;
            for (int c = 0; c < nch; ++c)
            {
                auto& s = ch[c];
                float hp = hpA * (s.hpY1 + x[c] - s.hpX1);
                s.hpX1 = x[c]; s.hpY1 = hp;
                float v = std::tanh (hp * drive);
                v = std::round (v * levels) / levels;
                if (s.holdC <= 0) { s.holdV = v; s.holdC = holdN; }
                s.holdC--;
                y[c] = s.holdV;
                lvl = juce::jmax (lvl, std::abs (y[c]));
            }
            env = lvl > env ? atk * env + (1.0f - atk) * lvl : rel * env + (1.0f - rel) * lvl;
            float envDb = juce::Decibels::gainToDecibels (env + 1.0e-6f);
            float over = envDb - (-20.0f);
            float grDb = over > 0.0f ? over * (1.0f - 1.0f / 6.0f) : 0.0f;
            float g = juce::Decibels::decibelsToGain (makeupDb - grDb);
            for (int c = 0; c < nch; ++c)
            {
                float wetS = std::tanh (y[c] * g);
                x[c] = x[c] * (1.0f - mix) + wetS * mix;
            }
        }

        if (hexOn)
        {
            lfo += lfoInc; if (lfo > juce::MathConstants<float>::twoPi) lfo -= juce::MathConstants<float>::twoPi;
            float ratio = hBase * (1.0f + hDet * 0.035f * std::sin (lfo));
            for (int c = 0; c < nch; ++c)
            {
                auto& s = ch[c];
                float v = hexShift ? s.hex.process (x[c], ratio) : x[c];
                v = juce::jlimit (-0.7f, 0.7f, v * hDrive);
                v = std::round (v * hLevels) / hLevels;
                if (s.hHoldC <= 0) { s.hHoldV = v; s.hHoldC = hHold; }
                s.hHoldC--;
                x[c] = s.hHoldV;
            }
        }

        d[0][i] = x[0];
        if (nch > 1) d[1][i] = x[1];
    }

    if (hexOn && hVerb > 0.001f)
    {
        wet.setSize (2, n, false, false, true);
        wet.copyFrom (0, 0, buffer, 0, 0, n);
        wet.copyFrom (1, 0, buffer, nch > 1 ? 1 : 0, 0, n);
        reverb.processStereo (wet.getWritePointer (0), wet.getWritePointer (1), n);
        float amt = hVerb * juce::jmin (1.0f, hex * 3.0f) * 0.6f;
        for (int c = 0; c < nch; ++c)
            buffer.addFrom (c, 0, wet, c, 0, n, amt);
    }

    buffer.applyGain (outG);
}

juce::AudioProcessorEditor* CrushProcessor::createEditor() { return new CrushEditor (*this); }

void CrushProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void CrushProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CrushProcessor(); }
