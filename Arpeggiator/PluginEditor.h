#pragma once
#include "PluginProcessor.h"

struct Pal
{
    static constexpr juce::uint32 bg = 0xffa1a5ae, head = 0xffbabcc4, dark = 0xff20242e, deep = 0xff10121a, orange = 0xffffb902,
                                  cyan = 0xff00eeff, cyanFill = 0xff00cadb, teal = 0xff0e8997, box = 0xffdedfe3, btn = 0xffcdcfd5,
                                  line = 0xff696e7a, track = 0xff575b67, border = 0xff454954, dim = 0xff888d95, label = 0xffdedfe3;
};

inline juce::Font arpFont (float h) { return juce::Font (h, juce::Font::bold); }

struct NumSlider : public juce::Slider
{
    std::function<juce::String (double)> fmt;
    juce::String kind;  // "offset", "box", "fill"
};

class ArpLnF : public juce::LookAndFeel_V4
{
public:
    ArpLnF();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return arpFont (17.f); }
    juce::Font getPopupMenuFont() override { return arpFont (16.f); }
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};

class Knob : public juce::Component
{
public:
    Knob (juce::RangedAudioParameter& p, const juce::String& lab, std::function<juce::String (double)> f, bool bipolar,
          int diameter, int width, int labelCy, int knobCy, int valueCy);
    void resized() override;
    void paint (juce::Graphics&) override;

private:
    juce::String label;
    std::function<juce::String (double)> fmt;
    int D, labelY, knobY, valueY;
    juce::Slider slider;
    juce::SliderParameterAttachment att;
};

class PatternView : public juce::Component
{
public:
    explicit PatternView (ArpProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void (int)> onNav;

private:
    ArpProcessor& proc;
};

class ExportButton : public juce::Component
{
public:
    explicit ExportButton (ArpProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    void mouseDown (const juce::MouseEvent&) override { started = false; }
    void mouseUp (const juce::MouseEvent&) override { started = false; }
    void mouseDrag (const juce::MouseEvent&) override;

private:
    ArpProcessor& proc;
    bool started = false;
};

class Panel : public juce::Component, private juce::Timer
{
public:
    explicit Panel (ArpProcessor&);
    ~Panel() override { setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    ArpProcessor& proc;
    ArpLnF lnf;
    PatternView pv;
    ExportButton bExport;
    juce::ComboBox cStyle, cGroove, cRetrig, cRoot, cScale;
    juce::TextButton bPower, bHold, bMs, bNote, bVelOn, bVelRet;
    NumSlider sOff, sRep, sDec, sTgt;
    std::unique_ptr<juce::ComboBoxParameterAttachment> aStyle, aGroove, aRetrig, aRoot, aScale;
    std::unique_ptr<juce::ButtonParameterAttachment> aPower, aHold, aVelOn, aVelRet;
    std::unique_ptr<juce::SliderParameterAttachment> aOff, aRep, aDec, aTgt;
    std::unique_ptr<juce::ParameterAttachment> aSync;
    std::unique_ptr<Knob> kRate, kRateMs, kDist, kSteps, kGate, kInt;
    int lastRetrig = 0;
    bool ledOn = false;
    juce::uint32 ledUntil = 0;
};

class ArpEditor : public juce::AudioProcessorEditor
{
public:
    explicit ArpEditor (ArpProcessor&);
    void resized() override;

private:
    Panel panel;
};
