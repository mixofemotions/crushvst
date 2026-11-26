#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <cmath>

// Pitch shifter granulaire a deux lignes a retard (temps reel, faible CPU)
struct PitchShifter
{
    void prepare (double sr)
    {
        W = (int) (sr * 0.04);
        size = 1;
        while (size < W * 2 + 8) size <<= 1;
        buf.assign ((size_t) size, 0.0f);
        w = 0;
        phase = 0.0f;
    }

    float process (float in, float ratio)
    {
        buf[(size_t) w] = in;
        float p1 = phase, p2 = phase + 0.5f;
        if (p2 >= 1.0f) p2 -= 1.0f;
        float out = tap (p1) * win (p1) + tap (p2) * win (p2);
        phase += (1.0f - ratio) / (float) W;
        if (phase >= 1.0f) phase -= 1.0f;
        if (phase < 0.0f)  phase += 1.0f;
        w = (w + 1) & (size - 1);
        return out;
    }

private:
    float tap (float p) const
    {
        float d = p * (float) W + 1.0f;
        float r = (float) w - d;
        while (r < 0.0f) r += (float) size;
        int i = (int) r;
        float f = r - (float) i;
        int i2 = (i + 1) & (size - 1);
        return buf[(size_t) i] * (1.0f - f) + buf[(size_t) i2] * f;
    }
    static float win (float p) { return 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * p); }

    std::vector<float> buf;
    int W = 1920, size = 4096, w = 0;
    float phase = 0.0f;
};

class CrushProcessor : public juce::AudioProcessor
{
public:
    CrushProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "CrushStudio"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float detectPitch();
    void updateTune();

    struct Chan
    {
        PitchShifter tune, hex;
        float hpX1 = 0, hpY1 = 0;
        int holdC = 0;  float holdV = 0;
        int hHoldC = 0; float hHoldV = 0;
    };
    Chan ch[2];

    double sr = 44100.0;
    float env = 0.0f;
    float lfo = 0.0f;

    // detection de pitch
    std::vector<float> ring, frame, diff;
    int ringPos = 0, hopCount = 0;
    float corr = 0.0f, ratioTgt = 1.0f, ratioCur = 1.0f, tuneAmt = 0.0f;

    juce::Reverb reverb;
    juce::AudioBuffer<float> wet;

    std::atomic<float> *crushP, *mixP, *outP, *keyP, *scaleP, *speedP, *tuneAmtP,
                       *hexP, *hexPitchP, *hexDetP, *hexVerbP;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrushProcessor)
};
