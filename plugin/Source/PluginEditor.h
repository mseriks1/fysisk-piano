#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "BrandMark.h"

namespace fpc
{
inline const juce::Colour bg      { 0xff14161a };
inline const juce::Colour panel   { 0xff1d2026 };
inline const juce::Colour line    { 0xff343a44 };
inline const juce::Colour accent  { FYSISK_UPRIGHT ? 0xffe07f5a : 0xffe8b04a };   // hammer, main colour (warm brass)
inline const juce::Colour wood    { 0xffc98a5a };   // body
inline const juce::Colour steel   { 0xff8fb8d8 };   // strings
inline const juce::Colour room    { 0xff4fd1c5 };   // room, tone
inline const juce::Colour text    { 0xffe6e8ec };
inline const juce::Colour dim     { 0xff8a919c };
}

class DialLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DialLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
};

// The EQ's frequency response, computed from the same filters the engine uses.
class EqCurve : public juce::Component
{
public:
    explicit EqCurve (PianoProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
    bool update();   // true if the curve changed
private:
    PianoProcessor& proc;
    piano::EqSettings last {};
    bool valid = false;
};

class PianoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PianoEditor (PianoProcessor&);
    ~PianoEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int baseW = 1000, baseH = 756;

private:
    void timerCallback() override;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };
    Knob& addKnob (const juce::String& id, const juce::String& text, const juce::String& tip, juce::Colour col);
    struct Section { juce::String name; juce::Colour col; juce::Rectangle<int> box; int from, to; };

    PianoProcessor& proc;
    DialLookAndFeel look;
    juce::TooltipWindow tooltips { this, 600 };
    juce::Component canvas;
    juce::Label title, subtitle, statusLabel;
    BrandMark brand;
    juce::OwnedArray<juce::TextButton> styleButtons;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Section> sections;
    juce::OwnedArray<juce::Label> sectionTitles;
    juce::ComboBox roomTypeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> roomTypeAttach;
    juce::ToggleButton polarityB[3] { juce::ToggleButton ("NORMAL"), juce::ToggleButton ("INVERTED"), juce::ToggleButton ("OFF") };
    std::unique_ptr<juce::ParameterAttachment> polarityAttach;
    juce::ToggleButton holdB { "SUSTAIN HOLD" }, softB { isUpright ? "SOFT PEDAL" : "UNA CORDA" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> holdAttach, softAttach;
    juce::Label polarityLabel;
    EqCurve eqCurve { proc };
    juce::ToggleButton eqOnB { "EQ ON" }, bassBellB { "LOW BELL" }, trebleBellB { "HIGH BELL" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> eqOnAttach, bassBellAttach, trebleBellAttach;
    juce::MidiKeyboardComponent keyboard;
    juce::Rectangle<int> topBox, pedalBox;
    bool sustainLed = false, softLed = false;
    float meterDb = -100.f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PianoEditor)
};
