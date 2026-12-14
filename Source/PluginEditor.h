#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

//==============================================================================
class DDLook : public juce::LookAndFeel_V4
{
public:
    DDLook();
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float sliderPos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
};

//==============================================================================
// A column of radio buttons for choice parameters (feet, wave, glide mode).
class ChoiceColumn : public juce::Component
{
public:
    ChoiceColumn (juce::RangedAudioParameter& p, const juce::StringArray& labels, juce::Colour colour);
    void resized() override;
private:
    void setIndex (int i);
    juce::OwnedArray<juce::TextButton> buttons;
    juce::ParameterAttachment attachment;
};

//==============================================================================
class Panel : public juce::Component
{
public:
    static constexpr int W = 1400, H = 760;
    explicit Panel (DustDreamProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override {}

private:
    struct SectionDef { juce::String title; juce::Colour colour; std::vector<juce::String> ids; };
    struct Control
    {
        juce::String label;
        juce::Rectangle<int> labelArea;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ToggleButton> toggle;
        std::unique_ptr<ChoiceColumn> choice;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bAtt;
    };
    struct SectionBox { juce::String title; juce::Colour colour; juce::Rectangle<int> area; };
    struct Badge { juce::String text; juce::Rectangle<int> area; };

    void buildRow (const juce::String& badge, int y, int h, const std::vector<SectionDef>& sections);
    void addControl (const juce::String& id, juce::Colour colour, juce::Rectangle<int> slot);
    void refreshPresetBox();

    DustDreamProcessor& proc;
    std::vector<ddp::Info> infos;
    std::vector<std::unique_ptr<Control>> controls;
    std::vector<SectionBox> boxes;
    std::vector<Badge> badges;

    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };

    friend class DustDreamEditor;
};

//==============================================================================
class DustDreamEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DustDreamEditor (DustDreamProcessor&);
    ~DustDreamEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff141210)); }

private:
    void timerCallback() override { panel.refreshPresetBox(); }

    DDLook look;
    Panel panel;
    juce::TooltipWindow tooltips { this, 700 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DustDreamEditor)
};
