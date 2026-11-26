#pragma once
#include "PluginProcessor.h"

class CrushEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CrushEditor (CrushProcessor&);
    ~CrushEditor() override { stopTimer(); }

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { repaint(); }

    struct Knob
    {
        juce::Slider s;
        juce::Label l;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a;
    };
    void addKnob (Knob&, const juce::String& id, const juce::String& name, juce::Colour c);
    static void place (Knob&, int x, int y, int w, int h);
    juce::Image loadImg (const juce::String& name);

    CrushProcessor& proc;
    Knob crush, mix, out, speed, amt, hex, hpitch, hdet, hverb;
    juce::ComboBox keyBox, scaleBox;
    juce::Label keyL, scaleL;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyA, scaleA;

    juce::Image imgCrush, imgYuri, imgSayori, imgNatsuki;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrushEditor)
};
