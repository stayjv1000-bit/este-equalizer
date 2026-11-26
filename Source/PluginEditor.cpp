#include "PluginEditor.h"
#include <array>
#include <utility>

namespace
{
void configureSlider(juce::Slider& slider)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 22);
    slider.setTextValueSuffix(" dB");
}
}

SimpleThreeBandEQAudioProcessorEditor::SimpleThreeBandEQAudioProcessorEditor(
    SimpleThreeBandEQAudioProcessor& processor)
    : AudioProcessorEditor(&processor), audioProcessor(processor)
{
    title.setText("Three Band EQ", juce::dontSendNotification);
    title.setJustificationType(juce::Justification::centred);
    title.setFont(juce::FontOptions(22.0f, juce::Font::bold));
    addAndMakeVisible(title);

    const std::array<std::pair<juce::Label*, const char*>, 4> labels {{
        { &bassLabel, "BASS · 120 Hz" }, { &midLabel, "MIDS · 1 kHz" },
        { &trebleLabel, "TREBLE · 8 kHz" }, { &outputLabel, "OUTPUT" }
    }};
    for (const auto& [label, text] : labels)
    {
        label->setText(text, juce::dontSendNotification);
        label->setJustificationType(juce::Justification::centred);
        addAndMakeVisible(*label);
    }

    for (auto* slider : { &bassSlider, &midSlider, &trebleSlider, &outputSlider })
    {
        configureSlider(*slider);
        addAndMakeVisible(*slider);
    }

    addAndMakeVisible(bypassButton);
    auto& state = audioProcessor.parameters;
    bassAttachment = std::make_unique<SliderAttachment>(state, "bass", bassSlider);
    midAttachment = std::make_unique<SliderAttachment>(state, "mid", midSlider);
    trebleAttachment = std::make_unique<SliderAttachment>(state, "treble", trebleSlider);
    outputAttachment = std::make_unique<SliderAttachment>(state, "output", outputSlider);
    bypassAttachment = std::make_unique<ButtonAttachment>(state, "bypass", bypassButton);

    setSize(600, 310);
}

void SimpleThreeBandEQAudioProcessorEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(juce::Colour::fromRGB(24, 27, 34));
    graphics.setColour(juce::Colour::fromRGB(47, 53, 65));
    graphics.drawRoundedRectangle(getLocalBounds().toFloat().reduced(8.0f), 12.0f, 1.0f);
}

void SimpleThreeBandEQAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(20);
    title.setBounds(area.removeFromTop(42));
    area.removeFromTop(8);
    auto controlArea = area.removeFromTop(190);
    const auto columnWidth = controlArea.getWidth() / 4;
    std::array<juce::Label*, 4> labels { &bassLabel, &midLabel, &trebleLabel, &outputLabel };
    std::array<juce::Slider*, 4> sliders { &bassSlider, &midSlider, &trebleSlider, &outputSlider };
    for (size_t i = 0; i < labels.size(); ++i)
    {
        auto column = controlArea.removeFromLeft(columnWidth);
        labels[i]->setBounds(column.removeFromTop(28));
        sliders[i]->setBounds(column.reduced(5, 0));
    }
    bypassButton.setBounds(area.removeFromTop(28).withSizeKeepingCentre(130, 28));
}
