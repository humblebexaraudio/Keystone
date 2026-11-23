#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

namespace ui
{
    constexpr int kBaseW = 1400, kBaseH = 900;

    struct Palette
    {
        juce::Colour base, light, dark;  // brushed metal
        juce::Colour letter;             // printed lettering
        juce::Colour engrave;            // the highlight/shadow under lettering and lines
        juce::Colour capTint;            // knob cap metal
        bool worn = false;               // vintage: darker worn edges + patina
        bool enamel = false;             // polished enamel instead of brushed metal
    };
    const Palette& palette (Finish f);
    const juce::Image& brushedMetal (Finish f); // cached, 2x base size

    juce::Font font (float height, bool bold = true, float kerning = 0.0f);
    juce::Font monoFont (float height, bool bold = true);
}

// ---------------------------------------------------------------- look and feel (knobs, readouts)
class KeystoneLookAndFeel : public juce::LookAndFeel_V4
{
public:
    KeystoneLookAndFeel();
    void setFinish (Finish f) { finish = f; }
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Slider::SliderLayout getSliderLayout (juce::Slider&) override;
    juce::Font getLabelFont (juce::Label&) override { return ui::monoFont (11.0f); }
    juce::Font getPopupMenuFont() override { return ui::font (14.0f, false); }

private:
    Finish finish = Finish::Silver;
};

class Knob : public juce::Slider
{
public:
    explicit Knob (bool small = false);
    bool isSmall() const { return smallKnob; }
private:
    bool smallKnob;
};

class SmallKnob : public Knob
{
public:
    SmallKnob() : Knob (true) {}
};

// Metal push button with a built-in LED.
class LedButton : public juce::Button
{
public:
    LedButton (const juce::String& label, juce::Colour ledColour);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    void setLed (juce::Colour c) { led = c; repaint(); }
    void setBlink (bool b) { blink = b; }
    bool blinkPhase = true;
private:
    juce::Colour led;
    bool blink = false;
};

// Horizontal LED-segment meter.
class LedMeter : public juce::Component
{
public:
    LedMeter (int segments, float minVal, float maxVal, bool fromRight = false)
        : numSeg (segments), lo (minVal), hi (maxVal), reversed (fromRight) {}
    void setValue (float v) { if (std::abs (v - value) > 1e-3f) { value = v; repaint(); } }
    void paint (juce::Graphics&) override;
    std::function<juce::Colour (int seg, int numSeg)> colourFor;
private:
    int numSeg; float lo, hi; bool reversed; float value = -1000.0f;
};

class KeystoneEditor;

// Black glass screens
class EqScreen : public juce::Component
{
public:
    explicit EqScreen (KeystoneProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void refresh();
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    float xForFreq (double f) const;
    double freqForX (float x) const;
    float yForDb (double db) const;
    double dbForY (float y) const;
    int nodeAt (juce::Point<float>) const;
    KeystoneProcessor& proc;
    keystone::Params shown;
    std::vector<float> total, profile;
    int dragBand = -1;
    bool first = true;
};

class ProfileScreen : public juce::Component
{
public:
    explicit ProfileScreen (KeystoneProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void refresh();
private:
    KeystoneProcessor& proc;
    juce::String key;
};

class Vectorscope : public juce::Component
{
public:
    explicit Vectorscope (KeystoneProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    KeystoneProcessor& proc;
};

class CorrelationMeter : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void setValue (float v, bool silentNow) { if (std::abs (v - value) > 0.003f || silentNow != silent) { value = v; silent = silentNow; repaint(); } }
private:
    float value = 1.0f; bool silent = true;
};

class LoudnessScreen : public juce::Component
{
public:
    explicit LoudnessScreen (KeystoneProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    KeystoneProcessor& proc;
};

class Readout : public juce::Component // small glass readout with a caption and a value
{
public:
    Readout (juce::String captionText, float valueSize) : caption (std::move (captionText)), size (valueSize) {}
    void set (const juce::String& v, const juce::String& sub = {}) { if (v != value || sub != subText) { value = v; subText = sub; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    juce::String caption, value, subText; float size;
};

class InstructionsOverlay : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { setVisible (false); }
};

// ---------------------------------------------------------------- the faceplate (fixed 1400 x 900, scaled)
class Faceplate : public juce::Component
{
public:
    explicit Faceplate (KeystoneProcessor&);
    ~Faceplate() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void tick();                     // ~30 Hz: meters, screens, finish
    void showFinishMenu();
    void showInstructions (bool show) { instructions.setVisible (show); if (show) instructions.toFront (false); }

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void addKnob (Knob& k, const juce::String& paramId, juce::Rectangle<int> bounds);
    void layoutChoice (std::vector<std::unique_ptr<LedButton>>& btns, const juce::String& id,
                       const juce::StringArray& names, juce::Colour led, int x0, int cols,
                       std::unique_ptr<juce::ParameterAttachment>& att);
    void applyFinish();
    void drawSection (juce::Graphics&, juce::Rectangle<int>, const juce::String& title) const;
    void drawLabel (juce::Graphics&, const juce::String&, juce::Rectangle<int>, float size = 11.0f,
                    juce::Justification j = juce::Justification::centred, float kerning = 0.12f) const;
    void drawScrew (juce::Graphics&, float cx, float cy, float angle) const;
    void drawPhaseLed (juce::Graphics&, float cx, float cy, juce::Colour on, bool lit, const juce::String& text) const;

    KeystoneProcessor& proc;
    KeystoneLookAndFeel lnf;
    Finish shownFinish = Finish::Silver;

    Knob amount;
    std::array<Knob, keystone::kNumBands> gainK;
    std::array<SmallKnob, keystone::kNumBands> freqK, qK;
    Knob widthK { false }, monoK { false }, targetK, gainLoudK, ceilingK;
    std::vector<std::unique_ptr<SliderAtt>> sliderAtts;

    std::vector<std::unique_ptr<LedButton>> eraBtns, genreBtns, styleBtns;
    std::unique_ptr<juce::ParameterAttachment> eraAtt, genreAtt, styleAtt;

    LedButton eqOnBtn { "EQ ON", juce::Colour (0xffff4a3a) };
    LedButton bypassBtn { "BYPASS", juce::Colour (0xffffb02e) };
    LedButton matchBtn { "MATCH", juce::Colour (0xff46e06a) };
    LedButton resetBtn { "RESET", juce::Colour (0xff46e06a) };
    LedButton helpBtn { "? INSTRUCTIONS", juce::Colour (0x00000000) };
    std::unique_ptr<ButtonAtt> eqOnAtt, bypassAtt;

    EqScreen eqScreen;
    ProfileScreen profileScreen;
    Vectorscope scope;
    CorrelationMeter corr;
    LoudnessScreen loudScreen;
    Readout spreadReadout { "STEREO SPREAD", 22.0f }, sideMidReadout { "SIDE / MID", 15.0f };
    LedMeter grMeter { 16, 0.0f, 12.0f }, glueMeter { 16, 0.0f, 6.0f };
    LedMeter outL { 16, -36.0f, 0.0f }, outR { 16, -36.0f, 0.0f };
    InstructionsOverlay instructions;

    float corrValue = 1.0f; bool corrSilent = true;
    float peakLDb = -100, peakRDb = -100;
    int blinkCounter = 0;

    friend class KeystoneEditor;
};

class KeystoneEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KeystoneEditor (KeystoneProcessor&);
    ~KeystoneEditor() override;
    void paint (juce::Graphics&) override {}
    void resized() override;
    void refreshNow() { face.tick(); } // used by the screenshot tool
    Faceplate& faceplate() { return face; }

private:
    void timerCallback() override { face.tick(); }
    KeystoneProcessor& proc;
    Faceplate face;
};
