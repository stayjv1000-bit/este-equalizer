#pragma once

#include "PluginProcessor.h"

class SimpleThreeBandEQAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit SimpleThreeBandEQAudioProcessorEditor(SimpleThreeBandEQAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    SimpleThreeBandEQAudioProcessor& audioProcessor;
    juce::Label title;
    juce::Label bassLabel, midLabel, trebleLabel, outputLabel;
    juce::Slider bassSlider, midSlider, trebleSlider, outputSlider;
    juce::ToggleButton bypassButton { "Bypass" };
    std::unique_ptr<SliderAttachment> bassAttachment, midAttachment;
    std::unique_ptr<SliderAttachment> trebleAttachment, outputAttachment;
    std::unique_ptr<ButtonAttachment> bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimpleThreeBandEQAudioProcessorEditor)
};
