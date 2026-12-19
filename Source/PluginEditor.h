#pragma once

#include "PluginProcessor.h"

class MixMasterAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit MixMasterAudioProcessorEditor (MixMasterAudioProcessor&);
    ~MixMasterAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Control
    {
        int row = 0;
        juce::String section;
        bool toggle = false;
        juce::Slider slider;
        juce::Label label;
        juce::ToggleButton button;
        std::unique_ptr<SliderAttachment> sliderAtt;
        std::unique_ptr<ButtonAttachment> buttonAtt;
    };

    struct Header
    {
        juce::String text;
        juce::Rectangle<int> area;
    };

    MixMasterAudioProcessor& proc;
    std::vector<std::unique_ptr<Control>> controls;
    std::vector<Header> headers;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixMasterAudioProcessorEditor)
};
