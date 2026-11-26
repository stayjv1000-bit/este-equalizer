#pragma once

#include "PluginProcessor.h"
#include <juce_dsp/juce_dsp.h>

class SimpleThreeBandEQAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit SimpleThreeBandEQAudioProcessorEditor(SimpleThreeBandEQAudioProcessor&);
    ~SimpleThreeBandEQAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class ResponseCurve final : public juce::Component, private juce::Timer
    {
    public:
        explicit ResponseCurve(SimpleThreeBandEQAudioProcessor&);
        void paint(juce::Graphics&) override;
        void mouseDown(const juce::MouseEvent&) override;
        void mouseDrag(const juce::MouseEvent&) override;
        void mouseUp(const juce::MouseEvent&) override;
        void mouseMove(const juce::MouseEvent&) override;

    private:
        void timerCallback() override;
        void updateSpectrum();
        juce::Rectangle<float> getPlotBounds() const;
        double frequencyForX(float x) const;
        float gainForY(float y) const;
        float yForGain(float gain) const;
        juce::Point<float> positionForPoint(int point) const;
        int hitTestPoint(juce::Point<float> position) const;
        void setParameterValue(const juce::String& parameterId, float value, bool bracketGesture);
        void endDragGesture();
        SimpleThreeBandEQAudioProcessor& processor;
        juce::dsp::FFT fft;
        juce::dsp::WindowingFunction<float> window;
        std::array<float, SimpleThreeBandEQAudioProcessor::analysisFftSize * 2> fftData {};
        std::array<float, SimpleThreeBandEQAudioProcessor::analysisFftSize / 2> spectrumDb {};
        bool hasSpectrum = false;
        int draggingPoint = -1;
        juce::Point<float> dragOffset;
        juce::AudioProcessorParameter* draggingFrequency = nullptr;
        juce::AudioProcessorParameter* draggingGain = nullptr;
    };

    SimpleThreeBandEQAudioProcessor& audioProcessor;
    std::unique_ptr<juce::LookAndFeel_V4> modernLookAndFeel;
    juce::Label title, subtitle;
    juce::Label bassLabel, midLabel, trebleLabel, outputLabel;
    ResponseCurve responseCurve;
    juce::Slider bassSlider, midSlider, trebleSlider, outputSlider;
    juce::ToggleButton bypassButton { "BYPASS" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttachment> bassAttachment, midAttachment;
    std::unique_ptr<SliderAttachment> trebleAttachment, outputAttachment;
    std::unique_ptr<ButtonAttachment> bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimpleThreeBandEQAudioProcessorEditor)
};
