#include "PluginEditor.h"

namespace
{
    const juce::Colour cCrush (0xffff6b5a), cTune (0xffb48cff), cHex (0xff4dd0ff);

    void drawChibi (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour hair,
                    juce::Colour outfit, float squish, const juce::Image& img, float jitter)
    {
        g.saveState();
        g.addTransform (juce::AffineTransform::scale (1.0f, squish, a.getCentreX(), a.getBottom())
                            .translated (jitter, 0.0f));
        if (img.isValid())
        {
            g.drawImage (img, a, juce::RectanglePlacement::centred);
        }
        else
        {
            const float w = a.getWidth(), h = a.getHeight(), cx = a.getCentreX(), y0 = a.getY();
            g.setColour (outfit);
            g.fillRoundedRectangle (cx - w * 0.22f, y0 + h * 0.58f, w * 0.44f, h * 0.42f, w * 0.08f);
            g.setColour (hair);
            g.fillEllipse (cx - w * 0.30f, y0 + h * 0.05f, w * 0.60f, h * 0.62f);
            g.setColour (juce::Colour (0xfffde0cf));
            g.fillEllipse (cx - w * 0.22f, y0 + h * 0.20f, w * 0.44f, h * 0.40f);
            g.setColour (hair);
            g.fillEllipse (cx - w * 0.24f, y0 + h * 0.10f, w * 0.48f, h * 0.20f);

            const float ey = y0 + h * 0.42f, ex = w * 0.10f, s = w * 0.035f;
            g.setColour (juce::Colour (0xff2a2438));
            if (squish < 0.8f)
            {
                juce::Path p;
                p.startNewSubPath (cx - ex - s, ey - s); p.lineTo (cx - ex + s, ey); p.lineTo (cx - ex - s, ey + s);
                p.startNewSubPath (cx + ex + s, ey - s); p.lineTo (cx + ex - s, ey); p.lineTo (cx + ex + s, ey + s);
                g.strokePath (p, juce::PathStrokeType (2.0f));
            }
            else
            {
                g.fillEllipse (cx - ex - s, ey - s * 1.3f, s * 2, s * 2.6f);
                g.fillEllipse (cx + ex - s, ey - s * 1.3f, s * 2, s * 2.6f);
            }
            g.drawLine (cx - w * 0.03f, y0 + h * 0.52f, cx + w * 0.03f, y0 + h * 0.52f, 1.5f);
        }
        g.restoreState();
    }
}

juce::Image CrushEditor::loadImg (const juce::String& name)
{
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                 .getChildFile ("CrushStudio").getChildFile (name + ".png");
    return f.existsAsFile() ? juce::ImageFileFormat::loadFrom (f) : juce::Image();
}

void CrushEditor::addKnob (Knob& k, const juce::String& id, const juce::String& name, juce::Colour c)
{
    k.s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    k.s.setColour (juce::Slider::rotarySliderFillColourId, c);
    k.s.setColour (juce::Slider::thumbColourId, juce::Colours::white);
    k.s.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff35354a));
    k.s.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha (0.85f));
    k.s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.l.setText (name, juce::dontSendNotification);
    k.l.setJustificationType (juce::Justification::centred);
    k.l.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.7f));
    k.l.setFont (juce::FontOptions (13.0f));
    addAndMakeVisible (k.s);
    addAndMakeVisible (k.l);
    k.a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.s);
}

void CrushEditor::place (Knob& k, int x, int y, int w, int h)
{
    k.l.setBounds (x, y, w, 16);
    k.s.setBounds (x, y + 16, w, h - 16);
}

CrushEditor::CrushEditor (CrushProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setSize (780, 520);

    addKnob (crush, "crush", "CRUSH", cCrush);
    addKnob (mix, "crushMix", "Mix", cCrush);
    addKnob (out, "out", "Output", cCrush);
    addKnob (speed, "speed", "Retune Speed", cTune);
    addKnob (amt, "tuneAmt", "Amount", cTune);
    addKnob (hex, "hex", "HEX", cHex);
    addKnob (hpitch, "hexPitch", "Pitch Up", cHex);
    addKnob (hdet, "hexDet", "Detune", cHex);
    addKnob (hverb, "hexVerb", "Reverb", cHex);

    auto setupCombo = [this] (juce::ComboBox& b, juce::Label& l, const juce::String& id, const juce::String& name)
    {
        if (auto* pc = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
            b.addItemList (pc->choices, 1);
        l.setText (name, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.7f));
        l.setFont (juce::FontOptions (13.0f));
        addAndMakeVisible (b);
        addAndMakeVisible (l);
    };
    setupCombo (keyBox, keyL, "key", "Key");
    setupCombo (scaleBox, scaleL, "scale", "Scale");
    keyA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "key", keyBox);
    scaleA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "scale", scaleBox);

    imgCrush = loadImg ("crush");
    imgYuri = loadImg ("yuri");
    imgSayori = loadImg ("sayori");
    imgNatsuki = loadImg ("natsuki");

    startTimerHz (30);
}

void CrushEditor::resized()
{
    const int cw = getWidth() / 3;
    const int r1 = 275, r2 = 390, cell = 118;

    place (crush, 0 * cw + 8, r1, cell, 115);
    place (mix, 0 * cw + 8 + cell + 8, r1, cell, 115);
    place (out, 0 * cw + 8, r2, cell, 115);

    keyL.setBounds (1 * cw + 8, r1 + 10, cell, 16);
    keyBox.setBounds (1 * cw + 18, r1 + 30, cell - 20, 28);
    scaleL.setBounds (1 * cw + 8 + cell + 8, r1 + 10, cell, 16);
    scaleBox.setBounds (1 * cw + 18 + cell + 8, r1 + 30, cell - 20, 28);
    place (speed, 1 * cw + 8, r2, cell, 115);
    place (amt, 1 * cw + 8 + cell + 8, r2, cell, 115);

    place (hex, 2 * cw + 8, r1, cell, 115);
    place (hpitch, 2 * cw + 8 + cell + 8, r1, cell, 115);
    place (hdet, 2 * cw + 8, r2, cell, 115);
    place (hverb, 2 * cw + 8 + cell + 8, r2, cell, 115);
}

void CrushEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff15151f), 0, 0,
                                             juce::Colour (0xff0b0b12), 0, (float) getHeight(), false));
    g.fillAll();

    const int cw = getWidth() / 3;
    const juce::Colour acc[3] = { cCrush, cTune, cHex };
    const char* titles[3] = { "CRUSH", "TUNE", "HEXD" };
    const char* subs[3] = { "voice crusher", "pitch correction", "bitcrush + glitch" };

    for (int i = 0; i < 3; ++i)
    {
        auto panel = juce::Rectangle<float> ((float) (i * cw + 6), 8.0f, (float) cw - 12.0f, (float) getHeight() - 16.0f);
        g.setColour (juce::Colour (0xff1c1c2a));
        g.fillRoundedRectangle (panel, 14.0f);
        g.setColour (acc[i].withAlpha (0.55f));
        g.drawRoundedRectangle (panel, 14.0f, 1.5f);

        g.setColour (acc[i]);
        g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
        g.drawText (titles[i], (int) panel.getX(), 16, (int) panel.getWidth(), 26, juce::Justification::centred);
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.setFont (juce::FontOptions (12.0f));
        g.drawText (subs[i], (int) panel.getX(), 40, (int) panel.getWidth(), 16, juce::Justification::centred);
    }

    // CRUSH : le perso s'ecrase quand on monte le crush (aucun gore)
    {
        float c = proc.apvts.getRawParameterValue ("crush")->load();
        float squish = 1.0f - 0.55f * c;
        juce::Rectangle<float> a (24.0f, 66.0f, (float) cw - 48.0f, 195.0f);
        drawChibi (g, a, juce::Colour (0xffe8a15a), juce::Colour (0xff6b5aff), squish, imgCrush, 0.0f);
        if (c > 0.02f)
        {
            float headTop = a.getBottom() - a.getHeight() * 0.95f * squish;
            float pw = a.getWidth() * 0.8f, px = a.getCentreX() - pw / 2;
            g.setColour (juce::Colour (0xff55556a));
            g.drawLine (px + 8, a.getY() - 6, px + 8, headTop - 14, 3.0f);
            g.drawLine (px + pw - 8, a.getY() - 6, px + pw - 8, headTop - 14, 3.0f);
            g.setColour (juce::Colour (0xff8a8aa5));
            g.fillRoundedRectangle (px, headTop - 14, pw, 14, 4.0f);
            if (c > 0.5f)
            {
                g.setColour (cCrush);
                g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
                g.drawText ("!!", (int) (px + pw + 2), (int) (a.getBottom() - 40), 24, 20, juce::Justification::left);
            }
        }
    }

    // TUNE : deux persos (images perso si dispo dans Documents/CrushStudio)
    {
        juce::Rectangle<float> a1 ((float) cw + 14.0f, 76.0f, (float) cw / 2 - 20.0f, 185.0f);
        juce::Rectangle<float> a2 (a1.getRight() + 8.0f, 76.0f, a1.getWidth(), 185.0f);
        drawChibi (g, a1, juce::Colour (0xff6a4fa8), juce::Colour (0xff3a2f5a), 1.0f, imgYuri, 0.0f);
        drawChibi (g, a2, juce::Colour (0xffff8a7a), juce::Colour (0xff8a3a3a), 1.0f, imgSayori, 0.0f);
    }

    // HEXD : le perso "glitche" quand on monte le hex
    {
        float h = proc.apvts.getRawParameterValue ("hex")->load();
        float jitter = h > 0.02f ? (rng.nextFloat() - 0.5f) * h * 10.0f : 0.0f;
        juce::Rectangle<float> a (2.0f * cw + 24.0f, 66.0f, (float) cw - 48.0f, 195.0f);
        drawChibi (g, a, juce::Colour (0xffff9ac2), juce::Colour (0xffd04a7a), 1.0f, imgNatsuki, jitter);
        if (h > 0.05f)
        {
            g.setColour (cHex.withAlpha (0.25f * h));
            for (int k = 0; k < 6; ++k)
                g.fillRect (a.getX(), a.getY() + rng.nextFloat() * a.getHeight(), a.getWidth(), 2.0f + rng.nextFloat() * 4.0f * h);
        }
    }
}
