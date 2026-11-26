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

        g.setColour(juce::Colour(0xff0d141e));
        g.fillEllipse(cx - radius, cy - radius, diameter, diameter);
        g.setColour(juce::Colour(0xff2a3949));
        g.drawEllipse(cx - radius, cy - radius, diameter, diameter, 1.0f);

        juce::Path track;
        track.addCentredArc(cx, cy, radius - 4.0f, radius - 4.0f, 0.0f, startAngle, endAngle, true);
        g.setColour(juce::Colour(0xff344456));
        g.strokePath(track, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
        juce::Path arc;
        arc.addCentredArc(cx, cy, radius - 4.0f, radius - 4.0f, 0.0f, startAngle, angle, true);
        g.setColour(accent);
        g.strokePath(arc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

        juce::Path pointer;
        pointer.startNewSubPath(cx, cy);
        pointer.lineTo(cx + std::cos(angle - juce::MathConstants<float>::halfPi) * radius * 0.55f,
                       cy + std::sin(angle - juce::MathConstants<float>::halfPi) * radius * 0.55f);
        g.setColour(bright);
        g.strokePath(pointer, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        g.setColour(accent);
        g.fillEllipse(cx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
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
        g.setColour(accent.withAlpha(0.55f));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 10.0f, 1.0f);
        g.setColour(accent);
        g.fillEllipse(bounds.getX() + 17.0f, bounds.getCentreY() - 3.5f, 7.0f, 7.0f);
        g.setColour(bright);
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText(active ? "BYPASS ON" : "BYPASS OFF",
                   button.getLocalBounds().withTrimmedLeft(28), juce::Justification::centred);
    }
};

float readParameter(SimpleThreeBandEQAudioProcessor& processor, const char* id)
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

void SimpleThreeBandEQAudioProcessorEditor::ResponseCurve::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(panel);
    g.fillRoundedRectangle(bounds, 16.0f);
    g.setColour(juce::Colour(0xff29394a));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 16.0f, 1.0f);

    g.setColour(muted);
    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.drawText("FREQUENCY RESPONSE", 22, 12, 210, 18, juce::Justification::centredLeft);
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.setColour(spectrumAccent);
    g.fillEllipse(static_cast<float>(getWidth() - 216), 18.0f, 6.0f, 6.0f);
    g.drawText("INPUT", getWidth() - 205, 12, 48, 18, juce::Justification::centredLeft);
    g.setColour(responseAccent);
    g.fillEllipse(static_cast<float>(getWidth() - 143), 18.0f, 6.0f, 6.0f);
    g.drawText("EQ CURVE", getWidth() - 132, 12, 108, 18, juce::Justification::centredLeft);

    auto plot = bounds.reduced(54.0f, 43.0f);
    plot.setBottom(plot.getBottom() - 19.0f);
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
        const auto total = bass + mid + treble + outputDb;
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
}

SimpleThreeBandEQAudioProcessorEditor::SimpleThreeBandEQAudioProcessorEditor(
    SimpleThreeBandEQAudioProcessor& processor)
    : AudioProcessorEditor(&processor), audioProcessor(processor),
      modernLookAndFeel(std::make_unique<ModernEqLookAndFeel>()), responseCurve(processor)
{
    setLookAndFeel(modernLookAndFeel.get());
    title.setText("THREE BAND EQ", juce::dontSendNotification);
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
