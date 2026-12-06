#include "PluginEditor.h"
#include "BinaryData.h"

using namespace GvColours;

// ================================================================ LookAndFeel

GvLookAndFeel::GvLookAndFeel()
{
    michroma = juce::Typeface::createSystemTypefaceFor (BinaryData::MichromaRegular_ttf,
                                                        BinaryData::MichromaRegular_ttfSize);

    setColour (juce::ComboBox::textColourId, ink);
    setColour (juce::ComboBox::backgroundColourId, bg);
    setColour (juce::ComboBox::outlineColourId, line);
    setColour (juce::ComboBox::arrowColourId, ink);
    setColour (juce::PopupMenu::backgroundColourId, bg);
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, green);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::Label::textColourId, ink);
}

juce::Font GvLookAndFeel::font (float height) const
{
    return juce::Font (juce::FontOptions (michroma).withHeight (height));
}

void GvLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                      float startAngle, float endAngle, juce::Slider& s)
{
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float size  = juce::jmin (bounds.getWidth(), bounds.getHeight());
    const float thick = juce::jmax (5.0f, size * 0.065f);
    const float r     = size * 0.5f - thick * 0.5f - 1.0f;
    const auto  c     = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const juce::PathStrokeType stroke (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    juce::Path track;
    track.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, endAngle, true);
    g.setColour (line);
    g.strokePath (track, stroke);

    if (pos > 0.001f)
    {
        juce::Path value;
        value.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, angle, true);
        g.setColour (s.findColour (juce::Slider::rotarySliderFillColourId));
        g.strokePath (value, stroke);
    }

    // botão central
    const float inner = r * 0.72f;
    g.setColour (juce::Colours::black.withAlpha (0.10f));
    g.fillEllipse (c.x - inner, c.y - inner + 3.0f, inner * 2.0f, inner * 2.0f);
    g.setColour (bg);
    g.fillEllipse (c.x - inner, c.y - inner, inner * 2.0f, inner * 2.0f);
    g.setColour (line);
    g.drawEllipse (c.x - inner, c.y - inner, inner * 2.0f, inner * 2.0f, 1.0f);

    // ponteiro
    const auto p1 = c.getPointOnCircumference (inner * 0.25f, angle);
    const auto p2 = c.getPointOnCircumference (inner * 0.78f, angle);
    g.setColour (ink);
    g.drawLine ({ p1, p2 }, juce::jmax (3.0f, size * 0.025f));
}

void GvLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<int> (0, 0, w, h).toFloat().reduced (0.5f);
    g.setColour (bg);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (box.isMouseOver (true) ? ink.withAlpha (0.5f) : line);
    g.drawRoundedRectangle (r, 8.0f, 1.0f);

    juce::Path arrow;
    const float ax = (float) w - 20.0f, ay = (float) h * 0.5f;
    arrow.startNewSubPath (ax - 4.0f, ay - 2.0f);
    arrow.lineTo (ax, ay + 2.5f);
    arrow.lineTo (ax + 4.0f, ay - 2.0f);
    g.setColour (ink);
    g.strokePath (arrow, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void GvLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 0, box.getWidth() - 30, box.getHeight());
    label.setFont (getComboBoxFont (box));
}

// ================================================================ Conteúdo

GvContent::GvContent (GvTuneLiteProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    logo = juce::ImageCache::getFromMemory (BinaryData::gv_logo_png, BinaryData::gv_logo_pngSize);

    keyBox.addItemList (proc.apvts.getParameter ("key")->getAllValueStrings(), 1);
    scaleBox.addItemList ({ "Major", "Minor", "Chromatic" }, 1);
    addAndMakeVisible (keyBox);
    addAndMakeVisible (scaleBox);

    for (auto* k : { &tuneKnob, &mixKnob })
    {
        k->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k->setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
        k->setMouseDragSensitivity (220);
        addAndMakeVisible (k);
    }
    tuneKnob.setColour (juce::Slider::rotarySliderFillColourId, ink);
    mixKnob.setColour (juce::Slider::rotarySliderFillColourId, green);
    tuneKnob.onValueChange = [this] { repaint(); };
    mixKnob.onValueChange  = [this] { repaint(); };

    keyAttach   = std::make_unique<ComboAttach>  (proc.apvts, "key",   keyBox);
    scaleAttach = std::make_unique<ComboAttach>  (proc.apvts, "scale", scaleBox);
    tuneAttach  = std::make_unique<SliderAttach> (proc.apvts, "tune",  tuneKnob);
    mixAttach   = std::make_unique<SliderAttach> (proc.apvts, "mix",   mixKnob);

    tuneKnob.setDoubleClickReturnValue (true, 85.0);
    mixKnob.setDoubleClickReturnValue (true, 100.0);

    startTimerHz (20);
}

GvContent::~GvContent()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

juce::String GvContent::noteName (int midi)
{
    if (midi < 0)
        return "--";
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return juce::String (names[midi % 12]) + juce::String (midi / 12 - 1);
}

void GvContent::timerCallback()
{
    const int in  = proc.engine.getDetectedNote();
    const int out = proc.engine.getTargetNote();
    if (in != shownIn || out != shownOut)
    {
        shownIn = in; shownOut = out;
        repaint (20, 230, 150, 60);
    }
}

void GvContent::paint (juce::Graphics& g)
{
    g.fillAll (bg);

    // cabeçalho: logo + nome + fabricante
    if (logo.isValid())
        g.drawImage (logo, juce::Rectangle<float> (20.0f, 13.0f, 58.0f, 36.0f),
                     juce::RectanglePlacement::centred);

    g.setColour (ink);
    g.setFont (lnf.font (18.0f));
    g.drawText ("GV TUNE LITE", 88, 16, 260, 30, juce::Justification::centredLeft);

    g.setColour (mute);
    g.setFont (lnf.font (9.5f));
    g.drawText ("GREEN VIEW RECORDS", 330, 16, 210, 30, juce::Justification::centredRight);

    // painel
    g.setColour (panel);
    g.fillRoundedRectangle (18.0f, 60.0f, 524.0f, 238.0f, 14.0f);

    // rótulos
    g.setColour (mute);
    g.setFont (lnf.font (10.0f));
    g.drawText ("KEY",   40,  82, 120, 16, juce::Justification::centredLeft);
    g.drawText ("SCALE", 40, 150, 120, 16, juce::Justification::centredLeft);
    g.drawText ("NOTA",  40, 232, 120, 16, juce::Justification::centredLeft);

    g.setColour (ink);
    g.setFont (lnf.font (13.0f));
    juce::String notes = noteName (shownIn);
    if (shownOut >= 0)
        notes << "  >  " << noteName (shownOut);
    g.drawText (notes, 40, 250, 150, 22, juce::Justification::centredLeft);

    // valores dos knobs
    g.setFont (lnf.font (12.0f));
    g.drawText ("TUNE " + juce::String (juce::roundToInt (tuneKnob.getValue())),
                195, 262, 190, 20, juce::Justification::centred);

    g.setColour (mute);
    g.setFont (lnf.font (10.0f));
    g.drawText ("MIX " + juce::String (juce::roundToInt (mixKnob.getValue())) + "%",
                420, 212, 100, 18, juce::Justification::centred);
    g.drawText ("SUAVE", 205, 238, 60, 14, juce::Justification::centredLeft);
    g.drawText ("ROBO",  315, 238, 60, 14, juce::Justification::centredRight);
}

void GvContent::resized()
{
    keyBox.setBounds   (40, 100, 120, 36);
    scaleBox.setBounds (40, 168, 120, 36);
    tuneKnob.setBounds (200,  72, 170, 170);
    mixKnob.setBounds  (425, 112,  90,  90);
}

// ================================================================ Editor

GvTuneLiteEditor::GvTuneLiteEditor (GvTuneLiteProcessor& p)
    : AudioProcessorEditor (p), content (p)
{
    addAndMakeVisible (content);
    content.setBounds (0, 0, GvContent::baseW, GvContent::baseH);

    setResizable (true, true);
    setResizeLimits (GvContent::baseW, GvContent::baseH, GvContent::baseW * 2, GvContent::baseH * 2);
    getConstrainer()->setFixedAspectRatio ((double) GvContent::baseW / GvContent::baseH);
    setSize (GvContent::baseW, GvContent::baseH);
}

void GvTuneLiteEditor::resized()
{
    const float scale = (float) getWidth() / (float) GvContent::baseW;
    content.setTransform (juce::AffineTransform::scale (scale));
}
