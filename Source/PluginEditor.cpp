#include "PluginEditor.h"
#include <array>
#include <cmath>
#include <utility>

namespace
{
const juce::Colour background { 0xff0b1018 };
const juce::Colour panel { 0xff121b27 };
const juce::Colour raisedPanel { 0xff192635 };
const juce::Colour muted { 0xff8596aa };
const juce::Colour bright { 0xffe8eef6 };
const juce::Colour bassAccent { 0xff52d6c7 };
const juce::Colour midAccent { 0xffaa8dff };
const juce::Colour trebleAccent { 0xffffbd69 };
const juce::Colour outputAccent { 0xff70b7ff };
const juce::Colour spectrumAccent { 0xff63aaff };
const juce::Colour responseAccent { 0xff75e4d7 };

class ModernEqLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float position, float startAngle, float endAngle,
                          juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height));
        const auto diameter = juce::jmin(bounds.getWidth(), bounds.getHeight()) - 12.0f;
        const auto radius = diameter * 0.5f;
        const auto cx = bounds.getCentreX();
        const auto cy = bounds.getCentreY();
        const auto angle = startAngle + position * (endAngle - startAngle);
        const auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId);
        const auto zeroPosition = slider.valueToProportionOfLength(0.0);

        // A soft shadow and a restrained metal gradient give the dial depth
        // without competing with the EQ graph.
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillEllipse(cx - radius, cy - radius + 2.0f, diameter, diameter);
        juce::ColourGradient metal(juce::Colour(0xff536273), cx, cy - radius,
                                   juce::Colour(0xff111923), cx, cy + radius, false);
        metal.addColour(0.42, juce::Colour(0xff263341));
        g.setGradientFill(metal);
        g.fillEllipse(cx - radius, cy - radius, diameter, diameter);
        g.setColour(juce::Colour(0xff2a3949));
        g.drawEllipse(cx - radius, cy - radius, diameter, diameter, 1.0f);

        constexpr int ledCount = 25;
        const auto sweep = endAngle - startAngle;
        const auto step = sweep / static_cast<float>(ledCount);
        const auto neutralIndex = juce::roundToInt(zeroPosition * static_cast<float>(ledCount));
        const auto valueIndex = juce::roundToInt(position * static_cast<float>(ledCount));

        // Each short arc is a separate LED. Gain LEDs grow from the zero mark
        // in either direction; frequency-independent controls still read from
        // their minimum to maximum position.
        for (int i = 0; i < ledCount; ++i)
        {
            const auto ledStart = startAngle + step * (static_cast<float>(i) + 0.16f);
            const auto ledEnd = startAngle + step * (static_cast<float>(i) + 0.82f);
            juce::Path led;
            led.addCentredArc(cx, cy, radius - 4.0f, radius - 4.0f, 0.0f,
                              ledStart, ledEnd, true);

            const auto isGain = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
            const auto isLit = isGain
                ? (position >= zeroPosition ? (i >= neutralIndex && i < valueIndex)
                                            : (i < neutralIndex && i >= valueIndex))
                : (i < valueIndex);

            if (isLit)
            {
                g.setColour(accent.withAlpha(0.22f));
                g.strokePath(led, juce::PathStrokeType(5.5f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
                g.setColour(accent.brighter(0.18f));
            }
            else
            {
                g.setColour(juce::Colour(0xff344456));
            }
            g.strokePath(led, juce::PathStrokeType(2.6f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        }

        if (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0)
        {
            const auto zeroAngle = startAngle + zeroPosition * sweep;
            const auto markerRadius = radius - 4.0f;
            const auto markerX = cx + std::cos(zeroAngle - juce::MathConstants<float>::halfPi) * markerRadius;
            const auto markerY = cy + std::sin(zeroAngle - juce::MathConstants<float>::halfPi) * markerRadius;
            g.setColour(bright.withAlpha(0.72f));
            g.fillEllipse(markerX - 2.0f, markerY - 2.0f, 4.0f, 4.0f);
        }

        juce::Path pointer;
        pointer.startNewSubPath(cx, cy);
        pointer.lineTo(cx + std::cos(angle - juce::MathConstants<float>::halfPi) * radius * 0.55f,
                       cy + std::sin(angle - juce::MathConstants<float>::halfPi) * radius * 0.55f);
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.strokePath(pointer, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        g.setColour(bright);
        g.strokePath(pointer, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        g.setColour(accent);
        g.fillEllipse(cx - 3.0f, cy - 3.0f, 6.0f, 6.0f);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool highlighted, bool pressed) override
    {
        auto bounds = button.getLocalBounds().toFloat();
        const auto active = button.getToggleState();
        const auto accent = active ? juce::Colour(0xffff758f) : bassAccent;
        auto fill = active ? juce::Colour(0xff3a202b) : raisedPanel;
        if (pressed) fill = fill.brighter(0.12f);
        else if (highlighted) fill = fill.brighter(0.07f);
        g.setColour(fill);
        g.fillRoundedRectangle(bounds, 10.0f);
        if (active)
        {
            g.setColour(accent.withAlpha(0.14f));
            g.fillEllipse(bounds.getX() + 12.0f, bounds.getCentreY() - 8.5f, 17.0f, 17.0f);
        }
        g.setColour(accent.withAlpha(0.55f));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 10.0f, 1.0f);
        g.setColour(accent.withAlpha(active ? 0.28f : 0.12f));
        g.fillEllipse(bounds.getX() + 16.0f, bounds.getCentreY() - 5.0f, 10.0f, 10.0f);
        g.setColour(accent);
        g.fillEllipse(bounds.getX() + 18.0f, bounds.getCentreY() - 3.0f, 6.0f, 6.0f);
        g.setColour(bright);
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText(active ? "BYPASS ON" : "BYPASS OFF",
                   button.getLocalBounds().withTrimmedLeft(28), juce::Justification::centred);
    }
};

float readParameter(SimpleThreeBandEQAudioProcessor& processor, const juce::String& id)
{
    return processor.parameters.getRawParameterValue(id)->load();
}

float bassShape(double frequency)
{
    const auto octaves = std::log2(frequency / 120.0);
    return static_cast<float>((1.0 - std::tanh(1.15 * octaves)) * 0.5);
}

float midShape(double frequency)
{
    const auto octaves = std::log2(frequency / 1000.0);
    return static_cast<float>(std::exp(-0.5 * std::pow(octaves / 0.85, 2.0)));
}

float trebleShape(double frequency)
{
    const auto octaves = std::log2(frequency / 8000.0);
    return static_cast<float>((1.0 + std::tanh(1.15 * octaves)) * 0.5);
}

float additionalPeakShape(double frequency, double centreFrequency)
{
    const auto octaves = std::log2(frequency / centreFrequency);
    return static_cast<float>(std::exp(-0.5 * std::pow(octaves / 0.65, 2.0)));
}

void configureSlider(juce::Slider& slider, juce::Colour accent)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 82, 24);
    slider.setTextValueSuffix(" dB");
    slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
    slider.setColour(juce::Slider::textBoxTextColourId, bright);
    slider.setColour(juce::Slider::textBoxBackgroundColourId, panel);
    slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}
}

SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::ResponseCurve(
    SimpleThreeBandEQAudioProcessor& processorToUse)
    : processor(processorToUse), fft(12),
      window(SimpleThreeBandEQAudioProcessor::analysisFftSize,
             juce::dsp::WindowingFunction<float>::hann, true)
{
    spectrumDb.fill(-96.0f);
    startTimerHz(24);
}

void SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::timerCallback()
{
    updateSpectrum();
    repaint();
}

void SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::updateSpectrum()
{
    constexpr auto fftSize = SimpleThreeBandEQAudioProcessor::analysisFftSize;
    processor.copyRecentAudioForAnalysis(fftData.data(), fftSize);
    window.multiplyWithWindowingTable(fftData.data(), fftSize);
    fft.performFrequencyOnlyForwardTransform(fftData.data());

    for (int bin = 0; bin < fftSize / 2; ++bin)
    {
        const auto magnitude = fftData[static_cast<size_t>(bin)] * (2.0f / static_cast<float>(fftSize));
        const auto targetDb = juce::jmax(-96.0f, juce::Decibels::gainToDecibels(magnitude, -96.0f));
        const auto smoothing = targetDb > spectrumDb[static_cast<size_t>(bin)] ? 0.55f : 0.18f;
        spectrumDb[static_cast<size_t>(bin)] +=
            smoothing * (targetDb - spectrumDb[static_cast<size_t>(bin)]);
    }
    hasSpectrum = true;
}

juce::Rectangle<float> SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::getPlotBounds() const
{
    auto plot = getLocalBounds().toFloat().reduced(54.0f, 43.0f);
    plot.setBottom(plot.getBottom() - 19.0f);
    return plot;
}

double SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::frequencyForX(float x) const
{
    const auto plot = getPlotBounds();
    const auto position = juce::jlimit(0.0f, 1.0f, (x - plot.getX()) / plot.getWidth());
    return 20.0 * std::pow(1000.0, static_cast<double>(position));
}

float SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::gainForY(float y) const
{
    const auto plot = getPlotBounds();
    const auto position = juce::jlimit(0.0f, 1.0f, (plot.getBottom() - y) / plot.getHeight());
    return -12.0f + position * 24.0f;
}

float SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::yForGain(float gain) const
{
    const auto plot = getPlotBounds();
    const auto position = (juce::jlimit(-12.0f, 12.0f, gain) + 12.0f) / 24.0f;
    return plot.getBottom() - position * plot.getHeight();
}

juce::Point<float> SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::positionForPoint(int point) const
{
    if (point < 3)
    {
        const std::array<double, 3> frequencies { 120.0, 1000.0, 8000.0 };
        const std::array<const char*, 3> parameterIds { "bass", "mid", "treble" };
        return { static_cast<float>(getPlotBounds().getX() +
                    std::log(frequencies[static_cast<size_t>(point)] / 20.0) / std::log(1000.0) * getPlotBounds().getWidth()),
                 yForGain(readParameter(processor, parameterIds[static_cast<size_t>(point)])) };
    }

    const auto extraIndex = point - 3;
    const auto frequencyId = SimpleThreeBandEQAudioProcessor::extraBandParameterId(extraIndex, "frequency");
    const auto gainId = SimpleThreeBandEQAudioProcessor::extraBandParameterId(extraIndex, "gain");
    const auto frequency = readParameter(processor, frequencyId);
    const auto x = getPlotBounds().getX() +
        static_cast<float>(std::log(frequency / 20.0) / std::log(1000.0)) * getPlotBounds().getWidth();
    return { x, yForGain(readParameter(processor, gainId)) };
}

int SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::hitTestPoint(juce::Point<float> position) const
{
    auto nearest = -1;
    auto nearestDistance = 16.0f;
    const auto pointCount = 3 + SimpleThreeBandEQAudioProcessor::extraBandCount;
    for (int point = 0; point < pointCount; ++point)
    {
        if (point >= 3 && readParameter(processor,
            SimpleThreeBandEQAudioProcessor::extraBandParameterId(point - 3, "active")) < 0.5f)
            continue;

        const auto distance = position.getDistanceFrom(positionForPoint(point));
        if (distance < nearestDistance)
        {
            nearest = point;
            nearestDistance = distance;
        }
    }
    return nearest;
}

void SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::setParameterValue(
    const juce::String& parameterId, float value, bool bracketGesture)
{
    if (auto* parameter = processor.parameters.getParameter(parameterId))
    {
        if (bracketGesture)
            parameter->beginChangeGesture();
        parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
        if (bracketGesture)
            parameter->endChangeGesture();
    }
}

void SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::endDragGesture()
{
    if (draggingFrequency != nullptr)
        draggingFrequency->endChangeGesture();
    if (draggingGain != nullptr)
        draggingGain->endChangeGesture();
    draggingFrequency = nullptr;
    draggingGain = nullptr;
    draggingPoint = -1;
}

void SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::mouseDown(const juce::MouseEvent& event)
{
    if (event.mods.isRightButtonDown())
    {
        if (!getPlotBounds().contains(event.position))
            return;

        const auto hit = hitTestPoint(event.position);
        if (hit >= 3)
        {
            setParameterValue(SimpleThreeBandEQAudioProcessor::extraBandParameterId(hit - 3, "active"),
                              0.0f, true);
            repaint();
            return;
        }
        if (hit >= 0)
            return;

        for (int i = 0; i < SimpleThreeBandEQAudioProcessor::extraBandCount; ++i)
        {
            if (readParameter(processor,
                SimpleThreeBandEQAudioProcessor::extraBandParameterId(i, "active")) < 0.5f)
            {
                setParameterValue(SimpleThreeBandEQAudioProcessor::extraBandParameterId(i, "frequency"),
                                  static_cast<float>(frequencyForX(event.position.x)), true);
                setParameterValue(SimpleThreeBandEQAudioProcessor::extraBandParameterId(i, "gain"),
                                  gainForY(event.position.y), true);
                setParameterValue(SimpleThreeBandEQAudioProcessor::extraBandParameterId(i, "active"),
                                  1.0f, true);
                repaint();
                return;
            }
        }
        return;
    }

    draggingPoint = hitTestPoint(event.position);
    if (draggingPoint < 0)
        return;

    const auto pointPosition = positionForPoint(draggingPoint);
    dragOffset = event.position - pointPosition;
    if (draggingPoint < 3)
    {
        const std::array<const char*, 3> parameterIds { "bass", "mid", "treble" };
        draggingGain = processor.parameters.getParameter(parameterIds[static_cast<size_t>(draggingPoint)]);
        if (draggingGain != nullptr)
            draggingGain->beginChangeGesture();
    }
    else
    {
        const auto extraIndex = draggingPoint - 3;
        draggingFrequency = processor.parameters.getParameter(
            SimpleThreeBandEQAudioProcessor::extraBandParameterId(extraIndex, "frequency"));
        draggingGain = processor.parameters.getParameter(
            SimpleThreeBandEQAudioProcessor::extraBandParameterId(extraIndex, "gain"));
        if (draggingFrequency != nullptr)
            draggingFrequency->beginChangeGesture();
        if (draggingGain != nullptr)
            draggingGain->beginChangeGesture();
    }
    setMouseCursor(juce::MouseCursor::DraggingHandCursor);
}

void SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::mouseDrag(const juce::MouseEvent& event)
{
    if (draggingPoint < 0)
        return;

    const auto adjustedPosition = event.position - dragOffset;
    if (draggingPoint < 3)
    {
        const std::array<const char*, 3> parameterIds { "bass", "mid", "treble" };
        setParameterValue(parameterIds[static_cast<size_t>(draggingPoint)], gainForY(adjustedPosition.y), false);
    }
    else
    {
        const auto extraIndex = draggingPoint - 3;
        setParameterValue(SimpleThreeBandEQAudioProcessor::extraBandParameterId(extraIndex, "frequency"),
                          static_cast<float>(frequencyForX(adjustedPosition.x)), false);
        setParameterValue(SimpleThreeBandEQAudioProcessor::extraBandParameterId(extraIndex, "gain"),
                          gainForY(adjustedPosition.y), false);
    }
    repaint();
}

void SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::mouseUp(const juce::MouseEvent&)
{
    endDragGesture();
    setMouseCursor(juce::MouseCursor::NormalCursor);
}

void SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::mouseMove(const juce::MouseEvent& event)
{
    setMouseCursor(hitTestPoint(event.position) >= 0 ? juce::MouseCursor::PointingHandCursor
                                                     : juce::MouseCursor::NormalCursor);
}

void SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(panel);
    g.fillRoundedRectangle(bounds, 16.0f);
    g.setColour(juce::Colour(0xff29394a));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 16.0f, 1.0f);

    g.setColour(muted);
    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.drawText("EQ RESPONSE  ·  RIGHT-CLICK TO ADD", 22, 12, 300, 18,
               juce::Justification::centredLeft);
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.setColour(spectrumAccent);
    g.fillEllipse(static_cast<float>(getWidth() - 216), 18.0f, 6.0f, 6.0f);
    g.drawText("INPUT", getWidth() - 205, 12, 48, 18, juce::Justification::centredLeft);
    g.setColour(responseAccent);
    g.fillEllipse(static_cast<float>(getWidth() - 143), 18.0f, 6.0f, 6.0f);
    g.drawText("EQ CURVE", getWidth() - 132, 12, 108, 18, juce::Justification::centredLeft);

    const auto plot = getPlotBounds();
    g.setColour(juce::Colour(0xff0c141e));
    g.fillRoundedRectangle(plot, 7.0f);

    constexpr double minFrequency = 20.0;
    constexpr double maxFrequency = 20000.0;
    constexpr float minDb = -24.0f;
    constexpr float maxDb = 24.0f;
    const auto bassDb = readParameter(processor, "bass");
    const auto midDb = readParameter(processor, "mid");
    const auto trebleDb = readParameter(processor, "treble");
    const auto outputDb = readParameter(processor, "output");
    std::array<float, SimpleThreeBandEQAudioProcessor::extraBandCount> extraFrequencies {};
    std::array<float, SimpleThreeBandEQAudioProcessor::extraBandCount> extraGains {};
    std::array<bool, SimpleThreeBandEQAudioProcessor::extraBandCount> extraActive {};
    for (int i = 0; i < SimpleThreeBandEQAudioProcessor::extraBandCount; ++i)
    {
        const auto index = static_cast<size_t>(i);
        extraActive[index] = readParameter(processor,
            SimpleThreeBandEQAudioProcessor::extraBandParameterId(i, "active")) >= 0.5f;
        extraFrequencies[index] = readParameter(processor,
            SimpleThreeBandEQAudioProcessor::extraBandParameterId(i, "frequency"));
        extraGains[index] = readParameter(processor,
            SimpleThreeBandEQAudioProcessor::extraBandParameterId(i, "gain"));
    }

    const auto xForFrequency = [&](double frequency)
    {
        const auto position = std::log(frequency / minFrequency) / std::log(maxFrequency / minFrequency);
        return plot.getX() + static_cast<float>(position) * plot.getWidth();
    };
    const auto yForDb = [&](float db)
    {
        const auto position = (juce::jlimit(minDb, maxDb, db) - minDb) / (maxDb - minDb);
        return plot.getBottom() - position * plot.getHeight();
    };

    for (const auto db : { -24.0f, -12.0f, 0.0f, 12.0f, 24.0f })
    {
        const auto y = yForDb(db);
        g.setColour(db == 0.0f ? juce::Colour(0xff526274) : juce::Colour(0xff263442));
        g.drawHorizontalLine(juce::roundToInt(y), plot.getX(), plot.getRight());
        g.setColour(db == 0.0f ? bright : muted);
        g.setFont(juce::FontOptions(9.0f));
        const auto dbText = juce::String(db > 0.0f ? "+" : "") + juce::String(static_cast<int>(db));
        g.drawText(dbText, 13, juce::roundToInt(y - 7.0f), 33, 14, juce::Justification::centredRight);
    }

    const std::array<std::pair<double, const char*>, 10> ticks {{
        { 20.0, "20" }, { 50.0, "50" }, { 100.0, "100" }, { 200.0, "200" },
        { 500.0, "500" }, { 1000.0, "1k" }, { 2000.0, "2k" }, { 5000.0, "5k" },
        { 10000.0, "10k" }, { 20000.0, "20k" }
    }};
    for (const auto& [frequency, label] : ticks)
    {
        const auto x = xForFrequency(frequency);
        g.setColour(juce::Colour(0xff263442));
        g.drawVerticalLine(juce::roundToInt(x), plot.getY(), plot.getBottom());
        g.setColour(muted);
        g.setFont(juce::FontOptions(9.0f));
        g.drawText(label, juce::roundToInt(x - 20.0f), juce::roundToInt(plot.getBottom() + 3.0f),
                   40, 14, juce::Justification::centred);
    }

    juce::Path spectrumPath, spectrumFill;
    if (hasSpectrum)
    {
        auto sampleRate = processor.getSampleRate();
        if (sampleRate <= 0.0)
            sampleRate = 44100.0;
        constexpr float spectrumFloorDb = -72.0f;
        constexpr float spectrumCeilingDb = -6.0f;
        constexpr int spectrumPoints = 220;
        for (int i = 0; i < spectrumPoints; ++i)
        {
            const auto fraction = static_cast<double>(i) / static_cast<double>(spectrumPoints - 1);
            const auto frequency = minFrequency * std::pow(maxFrequency / minFrequency, fraction);
            const auto bin = juce::jlimit(1, SimpleThreeBandEQAudioProcessor::analysisFftSize / 2 - 1,
                                          juce::roundToInt(frequency * static_cast<double>(SimpleThreeBandEQAudioProcessor::analysisFftSize) / sampleRate));
            const auto level = juce::jlimit(spectrumFloorDb, spectrumCeilingDb,
                                            spectrumDb[static_cast<size_t>(bin)]);
            const auto y = plot.getBottom() - (level - spectrumFloorDb) /
                           (spectrumCeilingDb - spectrumFloorDb) * plot.getHeight();
            const auto x = xForFrequency(frequency);
            if (i == 0)
            {
                spectrumPath.startNewSubPath(x, y);
                spectrumFill.startNewSubPath(x, plot.getBottom());
                spectrumFill.lineTo(x, y);
            }
            else
            {
                spectrumPath.lineTo(x, y);
                spectrumFill.lineTo(x, y);
            }
        }
        spectrumFill.lineTo(plot.getRight(), plot.getBottom());
        spectrumFill.closeSubPath();
        g.setColour(spectrumAccent.withAlpha(0.11f));
        g.fillPath(spectrumFill);
        g.setColour(spectrumAccent.withAlpha(0.88f));
        g.strokePath(spectrumPath, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
    }

    juce::Path bassPath, midPath, treblePath, combinedPath, fill;
    constexpr int pointCount = 180;
    const auto zeroY = yForDb(0.0f);
    for (int i = 0; i < pointCount; ++i)
    {
        const auto fraction = static_cast<double>(i) / static_cast<double>(pointCount - 1);
        const auto frequency = minFrequency * std::pow(maxFrequency / minFrequency, fraction);
        const auto x = xForFrequency(frequency);
        const auto bass = bassDb * bassShape(frequency);
        const auto mid = midDb * midShape(frequency);
        const auto treble = trebleDb * trebleShape(frequency);
        auto total = bass + mid + treble + outputDb;
        for (size_t band = 0; band < extraActive.size(); ++band)
            if (extraActive[band])
                total += extraGains[band] * additionalPeakShape(frequency, extraFrequencies[band]);
        const auto addPoint = [i, x](juce::Path& path, float y)
        {
            if (i == 0) path.startNewSubPath(x, y);
            else path.lineTo(x, y);
        };
        addPoint(bassPath, yForDb(bass));
        addPoint(midPath, yForDb(mid));
        addPoint(treblePath, yForDb(treble));
        addPoint(combinedPath, yForDb(total));
        if (i == 0) fill.startNewSubPath(x, zeroY);
        fill.lineTo(x, yForDb(total));
    }
    fill.lineTo(plot.getRight(), zeroY);
    fill.closeSubPath();
    g.setColour(bassAccent.withAlpha(0.40f));
    g.strokePath(bassPath, juce::PathStrokeType(1.1f));
    g.setColour(midAccent.withAlpha(0.40f));
    g.strokePath(midPath, juce::PathStrokeType(1.1f));
    g.setColour(trebleAccent.withAlpha(0.40f));
    g.strokePath(treblePath, juce::PathStrokeType(1.1f));
    g.setColour(bassAccent.withAlpha(0.10f));
    g.fillPath(fill);
    g.setColour(responseAccent);
    g.strokePath(combinedPath, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));

    const auto drawNode = [&g](juce::Point<float> position, juce::Colour colour,
                               const juce::String& label, bool selected)
    {
        const auto radius = selected ? 9.0f : 7.0f;
        g.setColour(juce::Colour(0xff0c141e));
        g.fillEllipse(position.x - radius - 2.0f, position.y - radius - 2.0f,
                      (radius + 2.0f) * 2.0f, (radius + 2.0f) * 2.0f);
        g.setColour(colour);
        g.fillEllipse(position.x - radius, position.y - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(juce::Colour(0xff101925));
        g.drawEllipse(position.x - radius, position.y - radius, radius * 2.0f, radius * 2.0f, 1.5f);
        if (label.isNotEmpty())
        {
            g.setColour(juce::Colour(0xff101925));
            g.setFont(juce::FontOptions(8.0f, juce::Font::bold));
            g.drawText(label, juce::Rectangle<int>(juce::roundToInt(position.x - 10.0f),
                                                   juce::roundToInt(position.y - 7.0f), 20, 14),
                       juce::Justification::centred);
        }
    };
    const std::array<double, 3> baseFrequencies { 120.0, 1000.0, 8000.0 };
    const std::array<float, 3> baseGains { bassDb, midDb, trebleDb };
    const std::array<juce::Colour, 3> baseColours { bassAccent, midAccent, trebleAccent };
    for (int i = 0; i < 3; ++i)
    {
        const auto index = static_cast<size_t>(i);
        const auto position = juce::Point<float>(xForFrequency(baseFrequencies[index]), yForGain(baseGains[index]));
        drawNode(position, baseColours[index], {}, draggingPoint == i);
    }
    for (int i = 0; i < SimpleThreeBandEQAudioProcessor::extraBandCount; ++i)
    {
        const auto index = static_cast<size_t>(i);
        if (!extraActive[index])
            continue;
        const auto position = juce::Point<float>(xForFrequency(extraFrequencies[index]), yForGain(extraGains[index]));
        drawNode(position, spectrumAccent, juce::String(i + 4), draggingPoint == i + 3);
    }
}

SimpleThreeBandEQAudioProcessorEditor::SimpleThreeBandEQAudioProcessorEditor(
    SimpleThreeBandEQAudioProcessor& processor)
    : AudioProcessorEditor(&processor), audioProcessor(processor),
      modernLookAndFeel(std::make_unique<ModernEqLookAndFeel>()), responseCurve(processor)
{
    setLookAndFeel(modernLookAndFeel.get());
    title.setText("BRUNO TEIXEIRA EQ", juce::dontSendNotification);
    title.setFont(juce::FontOptions(22.0f, juce::Font::bold));
    title.setColour(juce::Label::textColourId, bright);
    addAndMakeVisible(title);
    subtitle.setText("SIMPLE AUDIO  /  TONE SHAPING", juce::dontSendNotification);
    subtitle.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    subtitle.setColour(juce::Label::textColourId, muted);
    addAndMakeVisible(subtitle);

    const std::array<std::pair<juce::Label*, const char*>, 4> labels {{
        { &bassLabel, "BASS  ·  120 Hz" }, { &midLabel, "MID  ·  1 kHz" },
        { &trebleLabel, "TREBLE  ·  8 kHz" }, { &outputLabel, "OUTPUT" }
    }};
    for (const auto& [label, text] : labels)
    {
        label->setText(text, juce::dontSendNotification);
        label->setFont(juce::FontOptions(10.0f, juce::Font::bold));
        label->setColour(juce::Label::textColourId, muted);
        label->setJustificationType(juce::Justification::centred);
        addAndMakeVisible(*label);
    }

    configureSlider(bassSlider, bassAccent);
    configureSlider(midSlider, midAccent);
    configureSlider(trebleSlider, trebleAccent);
    configureSlider(outputSlider, outputAccent);
    for (auto* slider : { &bassSlider, &midSlider, &trebleSlider, &outputSlider })
    {
        slider->setLookAndFeel(modernLookAndFeel.get());
        addAndMakeVisible(*slider);
    }
    bypassButton.setClickingTogglesState(true);
    bypassButton.setLookAndFeel(modernLookAndFeel.get());
    addAndMakeVisible(bypassButton);
    addAndMakeVisible(responseCurve);

    auto& state = audioProcessor.parameters;
    bassAttachment = std::make_unique<SliderAttachment>(state, "bass", bassSlider);
    midAttachment = std::make_unique<SliderAttachment>(state, "mid", midSlider);
    trebleAttachment = std::make_unique<SliderAttachment>(state, "treble", trebleSlider);
    outputAttachment = std::make_unique<SliderAttachment>(state, "output", outputSlider);
    bypassAttachment = std::make_unique<ButtonAttachment>(state, "bypass", bypassButton);
    setSize(820, 590);
}

SimpleThreeBandEQAudioProcessorEditor::~SimpleThreeBandEQAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
    for (auto* slider : { &bassSlider, &midSlider, &trebleSlider, &outputSlider })
        slider->setLookAndFeel(nullptr);
    bypassButton.setLookAndFeel(nullptr);
}

void SimpleThreeBandEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(background);
    juce::ColourGradient gradient(juce::Colour(0xff172535), 0.0f, 0.0f,
                                  background, 0.0f, static_cast<float>(getHeight()), false);
    g.setGradientFill(gradient);
    g.fillRect(getLocalBounds());

    const auto header = juce::Rectangle<float>(18.0f, 18.0f, static_cast<float>(getWidth() - 36), 58.0f);
    g.setColour(juce::Colour(0xff111a25));
    g.fillRoundedRectangle(header, 14.0f);
    g.setColour(juce::Colour(0xff293a4b));
    g.drawRoundedRectangle(header.reduced(0.5f), 14.0f, 1.0f);

    const auto controls = juce::Rectangle<float>(18.0f, 378.0f, static_cast<float>(getWidth() - 36), 190.0f);
    g.setColour(juce::Colour(0xff101925));
    g.fillRoundedRectangle(controls, 16.0f);
    g.setColour(juce::Colour(0xff263747));
    g.drawRoundedRectangle(controls.reduced(0.5f), 16.0f, 1.0f);

    g.setColour(juce::Colour(0xff273747));
    g.drawVerticalLine(getWidth() - 168, 32.0f, 61.0f);
    g.setColour(bassAccent);
    g.fillEllipse(35.0f, 35.0f, 22.0f, 22.0f);
    g.setColour(background);
    g.drawEllipse(40.0f, 40.0f, 12.0f, 12.0f, 2.0f);
    g.drawLine(46.0f, 37.0f, 46.0f, 46.0f, 2.0f);

    g.setColour(muted);
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.drawText("TONE  /  OUTPUT", 36, 385, 160, 18, juce::Justification::centredLeft);
}

void SimpleThreeBandEQAudioProcessorEditor::resized()
{
    title.setBounds(73, 24, 310, 30);
    subtitle.setBounds(75, 49, 280, 17);
    bypassButton.setBounds(getWidth() - 153, 29, 118, 36);
    responseCurve.setBounds(18, 88, getWidth() - 36, 274);

    constexpr int top = 407;
    constexpr int left = 34;
    const auto columnWidth = (getWidth() - 68) / 4;
    std::array<juce::Label*, 4> labels { &bassLabel, &midLabel, &trebleLabel, &outputLabel };
    std::array<juce::Slider*, 4> sliders { &bassSlider, &midSlider, &trebleSlider, &outputSlider };
    for (size_t i = 0; i < labels.size(); ++i)
    {
        const auto x = left + static_cast<int>(i) * columnWidth;
        labels[i]->setBounds(x, top, columnWidth, 22);
        sliders[i]->setBounds(x + (columnWidth - 132) / 2, top + 18, 132, 142);
    }
}

