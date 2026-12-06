#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace GvColours
{
    const juce::Colour bg    { 0xfff1f1ec };
    const juce::Colour panel { 0xffe2e2db };
    const juce::Colour ink   { 0xff111111 };
    const juce::Colour mute  { 0xff5d5f58 };
    const juce::Colour line  { 0xffc6c7be };
    const juce::Colour green { 0xff1fa34a };
}

class GvLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GvLookAndFeel();

    juce::Font font (float height) const;

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override       { return font (13.0f); }
    juce::Font getPopupMenuFont() override                      { return font (13.0f); }
    juce::Font getLabelFont (juce::Label&) override             { return font (12.0f); }

private:
    juce::Typeface::Ptr michroma;
};

// Todo o conteúdo é desenhado em 560x316 e escalado quando a janela muda de tamanho.
class GvContent : public juce::Component, private juce::Timer
{
public:
    explicit GvContent (GvTuneLiteProcessor&);
    ~GvContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int baseW = 560, baseH = 316;

private:
    void timerCallback() override;
    static juce::String noteName (int midi);

    GvTuneLiteProcessor& proc;
    GvLookAndFeel lnf;
    juce::Image logo;

    juce::ComboBox keyBox, scaleBox;
    juce::Slider tuneKnob, mixKnob;

    using ComboAttach  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SliderAttach = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<ComboAttach>  keyAttach, scaleAttach;
    std::unique_ptr<SliderAttach> tuneAttach, mixAttach;

    int shownIn = -2, shownOut = -2;
};

class GvTuneLiteEditor : public juce::AudioProcessorEditor
{
public:
    explicit GvTuneLiteEditor (GvTuneLiteProcessor&);
    void resized() override;

private:
    GvContent content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GvTuneLiteEditor)
};
