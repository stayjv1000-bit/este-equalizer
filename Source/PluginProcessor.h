#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

class SimpleThreeBandEQAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int extraBandCount = 8;
    static constexpr int analysisFftSize = 4096;
    static juce::String extraBandParameterId(int index, const char* property);

    SimpleThreeBandEQAudioProcessor();

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destinationData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void copyRecentAudioForAnalysis(float* destination, int numSamples) const noexcept;

    juce::AudioProcessorValueTreeState parameters;

private:
    class Biquad
    {
    public:
        void setCoefficients(double b0, double b1, double b2,
                             double a0, double a1, double a2);
        void reset();
        float process(float input);

    private:
        double c0 = 1.0, c1 = 0.0, c2 = 0.0, d1 = 0.0, d2 = 0.0;
        double x1 = 0.0, x2 = 0.0, y1 = 0.0, y2 = 0.0;
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateFilters(float bassDb, float midDb, float trebleDb);
    void updateExtraFilters();
    void setPeakCoefficients(Biquad& filter, double frequency, double gainDb, double q);

    std::array<Biquad, 2> bassFilters;
    std::array<Biquad, 2> midFilters;
    std::array<Biquad, 2> trebleFilters;
    std::array<std::array<Biquad, 2>, extraBandCount> extraFilters;
    std::array<std::atomic<float>*, extraBandCount> extraActiveParameters {};
    std::array<std::atomic<float>*, extraBandCount> extraFrequencyParameters {};
    std::array<std::atomic<float>*, extraBandCount> extraGainParameters {};
    std::array<float, extraBandCount> lastExtraFrequencies {};
    std::array<float, extraBandCount> lastExtraGains {};
    std::array<bool, extraBandCount> lastExtraActive {};
    std::array<std::atomic<float>, analysisFftSize> analysisBuffer;
    std::atomic<uint64_t> analysisWritePosition { 0 };
    double currentSampleRate = 44100.0;
    float lastBassDb = 1000.0f;
    float lastMidDb = 1000.0f;
    float lastTrebleDb = 1000.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimpleThreeBandEQAudioProcessor)
};
