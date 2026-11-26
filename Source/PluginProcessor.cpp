#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr auto bassId = "bass";
constexpr auto midId = "mid";
constexpr auto trebleId = "treble";
constexpr auto outputId = "output";
constexpr auto bypassId = "bypass";

juce::ParameterID parameterId(const char* id)
{
    return { id, 1 };
}
}

SimpleThreeBandEQAudioProcessor::SimpleThreeBandEQAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    for (auto& sample : analysisBuffer)
        sample.store(0.0f, std::memory_order_relaxed);
}

juce::AudioProcessorValueTreeState::ParameterLayout
SimpleThreeBandEQAudioProcessor::createParameterLayout()
{
    using Float = juce::AudioParameterFloat;
    using Range = juce::NormalisableRange<float>;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<Float>(parameterId(bassId), "Bass", Range(-12.0f, 12.0f, 0.1f), 0.0f, "dB"));
    layout.add(std::make_unique<Float>(parameterId(midId), "Mids", Range(-12.0f, 12.0f, 0.1f), 0.0f, "dB"));
    layout.add(std::make_unique<Float>(parameterId(trebleId), "Treble", Range(-12.0f, 12.0f, 0.1f), 0.0f, "dB"));
    layout.add(std::make_unique<Float>(parameterId(outputId), "Output", Range(-12.0f, 12.0f, 0.1f), 0.0f, "dB"));
    layout.add(std::make_unique<juce::AudioParameterBool>(parameterId(bypassId), "Bypass", false));
    return layout;
}

bool SimpleThreeBandEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    if (input != output)
        return false;
    return input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo();
}

void SimpleThreeBandEQAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate;
    for (auto& filter : bassFilters) filter.reset();
    for (auto& filter : midFilters) filter.reset();
    for (auto& filter : trebleFilters) filter.reset();
    lastBassDb = lastMidDb = lastTrebleDb = 1000.0f;
}

void SimpleThreeBandEQAudioProcessor::releaseResources()
{
}

void SimpleThreeBandEQAudioProcessor::Biquad::setCoefficients(
    double b0, double b1, double b2, double a0, double a1, double a2)
{
    c0 = b0 / a0;
    c1 = b1 / a0;
    c2 = b2 / a0;
    d1 = a1 / a0;
    d2 = a2 / a0;
}

void SimpleThreeBandEQAudioProcessor::Biquad::reset()
{
    x1 = x2 = y1 = y2 = 0.0;
}

float SimpleThreeBandEQAudioProcessor::Biquad::process(float input)
{
    const auto output = c0 * input + c1 * x1 + c2 * x2 - d1 * y1 - d2 * y2;
    x2 = x1;
    x1 = input;
    y2 = y1;
    y1 = output;
    return static_cast<float>(output);
}

void SimpleThreeBandEQAudioProcessor::updateFilters(float bassDb, float midDb, float trebleDb)
{
    const auto updateLowShelf = [this](Biquad& filter, double frequency, double gainDb)
    {
        frequency = std::min(frequency, currentSampleRate * 0.45);
        const auto a = std::pow(10.0, gainDb / 40.0);
        const auto w0 = 2.0 * juce::MathConstants<double>::pi * frequency / currentSampleRate;
        const auto cosine = std::cos(w0);
        const auto sine = std::sin(w0);
        const auto alpha = sine * 0.5 * std::sqrt(2.0);
        const auto rootA = std::sqrt(a);
        filter.setCoefficients(
            a * ((a + 1.0) - (a - 1.0) * cosine + 2.0 * rootA * alpha),
            2.0 * a * ((a - 1.0) - (a + 1.0) * cosine),
            a * ((a + 1.0) - (a - 1.0) * cosine - 2.0 * rootA * alpha),
            (a + 1.0) + (a - 1.0) * cosine + 2.0 * rootA * alpha,
            -2.0 * ((a - 1.0) + (a + 1.0) * cosine),
            (a + 1.0) + (a - 1.0) * cosine - 2.0 * rootA * alpha);
    };

    const auto updateHighShelf = [this](Biquad& filter, double frequency, double gainDb)
    {
        frequency = std::min(frequency, currentSampleRate * 0.45);
        const auto a = std::pow(10.0, gainDb / 40.0);
        const auto w0 = 2.0 * juce::MathConstants<double>::pi * frequency / currentSampleRate;
        const auto cosine = std::cos(w0);
        const auto sine = std::sin(w0);
        const auto alpha = sine * 0.5 * std::sqrt(2.0);
        const auto rootA = std::sqrt(a);
        filter.setCoefficients(
            a * ((a + 1.0) + (a - 1.0) * cosine + 2.0 * rootA * alpha),
            -2.0 * a * ((a - 1.0) + (a + 1.0) * cosine),
            a * ((a + 1.0) + (a - 1.0) * cosine - 2.0 * rootA * alpha),
            (a + 1.0) - (a - 1.0) * cosine + 2.0 * rootA * alpha,
            2.0 * ((a - 1.0) - (a + 1.0) * cosine),
            (a + 1.0) - (a - 1.0) * cosine - 2.0 * rootA * alpha);
    };

    const auto updatePeak = [this](Biquad& filter, double frequency, double gainDb, double q)
    {
        frequency = std::min(frequency, currentSampleRate * 0.45);
        const auto a = std::pow(10.0, gainDb / 40.0);
        const auto w0 = 2.0 * juce::MathConstants<double>::pi * frequency / currentSampleRate;
        const auto alpha = std::sin(w0) / (2.0 * q);
        const auto cosine = std::cos(w0);
        filter.setCoefficients(1.0 + alpha * a, -2.0 * cosine, 1.0 - alpha * a,
                               1.0 + alpha / a, -2.0 * cosine, 1.0 - alpha / a);
    };

    for (auto& filter : bassFilters) updateLowShelf(filter, 120.0, bassDb);
    for (auto& filter : midFilters) updatePeak(filter, 1000.0, midDb, 0.707);
    for (auto& filter : trebleFilters) updateHighShelf(filter, 8000.0, trebleDb);
    lastBassDb = bassDb;
    lastMidDb = midDb;
    lastTrebleDb = trebleDb;
}

void SimpleThreeBandEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                                    juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const auto inputChannels = getTotalNumInputChannels();
    const auto outputChannels = getTotalNumOutputChannels();
    for (auto channel = inputChannels; channel < outputChannels; ++channel)
        buffer.clear(channel, 0, buffer.getNumSamples());

    auto writePosition = analysisWritePosition.load(std::memory_order_relaxed);
    const auto sampleCount = buffer.getNumSamples();
    for (auto sample = 0; sample < sampleCount; ++sample)
    {
        float monoSample = 0.0f;
        for (auto channel = 0; channel < inputChannels; ++channel)
            monoSample += buffer.getReadPointer(channel)[sample];
        if (inputChannels > 0)
            monoSample /= static_cast<float>(inputChannels);

        analysisBuffer[static_cast<size_t>(writePosition & (analysisFftSize - 1))]
            .store(monoSample, std::memory_order_relaxed);
        ++writePosition;
    }
    analysisWritePosition.store(writePosition, std::memory_order_release);

    if (parameters.getRawParameterValue(bypassId)->load() >= 0.5f)
        return;

    const auto bassDb = parameters.getRawParameterValue(bassId)->load();
    const auto midDb = parameters.getRawParameterValue(midId)->load();
    const auto trebleDb = parameters.getRawParameterValue(trebleId)->load();
    if (bassDb != lastBassDb || midDb != lastMidDb || trebleDb != lastTrebleDb)
        updateFilters(bassDb, midDb, trebleDb);

    const auto outputGain = juce::Decibels::decibelsToGain(parameters.getRawParameterValue(outputId)->load());
    for (auto channel = 0; channel < inputChannels; ++channel)
    {
        auto* samples = buffer.getWritePointer(channel);
        auto& bass = bassFilters[static_cast<size_t>(channel)];
        auto& mid = midFilters[static_cast<size_t>(channel)];
        auto& treble = trebleFilters[static_cast<size_t>(channel)];
        for (auto sample = 0; sample < buffer.getNumSamples(); ++sample)
            samples[sample] = treble.process(mid.process(bass.process(samples[sample]))) * outputGain;
    }
}

void SimpleThreeBandEQAudioProcessor::copyRecentAudioForAnalysis(float* destination,
                                                                   int numSamples) const noexcept
{
    if (destination == nullptr || numSamples <= 0)
        return;

    const auto count = juce::jmin(numSamples, analysisFftSize);
    const auto writePosition = analysisWritePosition.load(std::memory_order_acquire);
    const auto available = static_cast<int>(juce::jmin<uint64_t>(writePosition,
                                                                 static_cast<uint64_t>(count)));
    const auto missing = count - available;
    std::fill(destination, destination + missing, 0.0f);
    const auto firstSample = writePosition - static_cast<uint64_t>(available);
    for (auto i = 0; i < available; ++i)
    {
        const auto position = (firstSample + static_cast<uint64_t>(i)) & (analysisFftSize - 1);
        destination[missing + i] = analysisBuffer[static_cast<size_t>(position)].load(std::memory_order_relaxed);
    }
    if (count < numSamples)
        std::fill(destination + count, destination + numSamples, 0.0f);
}

void SimpleThreeBandEQAudioProcessor::getStateInformation(juce::MemoryBlock& destinationData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destinationData);
}

void SimpleThreeBandEQAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* SimpleThreeBandEQAudioProcessor::createEditor()
{
    return new SimpleThreeBandEQAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SimpleThreeBandEQAudioProcessor();
}
