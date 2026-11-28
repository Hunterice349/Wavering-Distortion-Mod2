
#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <vector>

//==============================================================================
// Gothic Look And Feel
//==============================================================================

WaveringAudioProcessorEditor::GothicLookAndFeel::GothicLookAndFeel()
{
    setColour (juce::TextButton::buttonColourId, graphite);
    setColour (juce::TextButton::buttonOnColourId, neonRed);
    setColour (juce::TextButton::textColourOnId, bgBlack);
    setColour (juce::TextButton::textColourOffId, textSilver);
    setColour (juce::Label::textColourId, textSilver);
    setColour (juce::Label::backgroundColourId,
               juce::Colours::transparentBlack);
}

void WaveringAudioProcessorEditor::GothicLookAndFeel::drawRotarySlider (
    juce::Graphics& g,
    int x, int y, int width, int height,
    float sliderPos,
    const float rotaryStartAngle,
    const float rotaryEndAngle,
    juce::Slider&)
{
    // Use a centred square so every circular element remains perfectly round.
    const float size = juce::jmax (
        1.0f,
        juce::jmin (static_cast<float> (width),
                    static_cast<float> (height)) - 6.0f);

    auto bounds = juce::Rectangle<float> (
        static_cast<float> (x) + (static_cast<float> (width) - size) * 0.5f,
        static_cast<float> (y) + (static_cast<float> (height) - size) * 0.5f,
        size,
        size);

    const auto centre = bounds.getCentre();
    const float radius = size * 0.5f;

    const float angle = rotaryStartAngle
        + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const float ringRadius = radius * 0.88f;
    const float lineWidth = juce::jmax (2.0f, radius * 0.085f);

    g.setColour (juce::Colours::black);
    g.fillEllipse (bounds);

    juce::ColourGradient rim (
        juce::Colour (0xff777777),
        centre.x, bounds.getY(),
        juce::Colour (0xff111111),
        centre.x, bounds.getBottom(),
        false);

    g.setGradientFill (rim);
    g.fillEllipse (bounds.reduced (1.0f));

    juce::Path backgroundArc;
    backgroundArc.addCentredArc (
        centre.x, centre.y,
        ringRadius, ringRadius,
        0.0f,
        rotaryStartAngle,
        rotaryEndAngle,
        true);

    g.setColour (juce::Colour (0xff292929));
    g.strokePath (backgroundArc,
                  juce::PathStrokeType (lineWidth));

    juce::Path valueArc;
    valueArc.addCentredArc (
        centre.x, centre.y,
        ringRadius, ringRadius,
        0.0f,
        rotaryStartAngle,
        angle,
        true);

    g.setColour (neonRed.withAlpha (0.13f));
    g.strokePath (valueArc,
                  juce::PathStrokeType (lineWidth + 9.0f));

    g.setColour (bloodRed.withAlpha (0.75f));
    g.strokePath (valueArc,
                  juce::PathStrokeType (lineWidth + 3.0f));

    g.setColour (neonRed);
    g.strokePath (valueArc,
                  juce::PathStrokeType (lineWidth));

    auto knobBounds = bounds.reduced (radius * 0.31f);

    juce::ColourGradient knobGradient (
        juce::Colour (0xff555555),
        knobBounds.getX(), knobBounds.getY(),
        juce::Colour (0xff101010),
        knobBounds.getRight(), knobBounds.getBottom(),
        false);

    g.setGradientFill (knobGradient);
    g.fillEllipse (knobBounds);

    g.setColour (juce::Colour (0xff858585).withAlpha (0.65f));
    g.drawEllipse (knobBounds, 1.2f);

    juce::Path highlight;
    highlight.addArc (
        knobBounds.getX() + 3.0f,
        knobBounds.getY() + 3.0f,
        knobBounds.getWidth() - 6.0f,
        knobBounds.getHeight() - 6.0f,
        juce::MathConstants<float>::pi * 1.15f,
        juce::MathConstants<float>::pi * 1.85f,
        true);

    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.strokePath (highlight, juce::PathStrokeType (2.0f));

    const juce::Point<float> indicatorPoint (
        centre.x + std::cos (
            angle - juce::MathConstants<float>::halfPi) * radius * 0.51f,
        centre.y + std::sin (
            angle - juce::MathConstants<float>::halfPi) * radius * 0.51f);

    juce::Path indicator;
    indicator.startNewSubPath (centre);
    indicator.lineTo (indicatorPoint);

    g.setColour (neonRed.withAlpha (0.25f));
    g.strokePath (indicator, juce::PathStrokeType (6.0f));

    g.setColour (neonRed);
    g.strokePath (indicator, juce::PathStrokeType (2.5f));

    g.setColour (juce::Colour (0xffff6680));
    g.fillEllipse (centre.x - 2.5f, centre.y - 2.5f, 5.0f, 5.0f);
}

juce::Font WaveringAudioProcessorEditor::GothicLookAndFeel::getLabelFont (
    juce::Label&)
{
    return juce::Font ("Georgia", 13.0f, juce::Font::bold);
}

void WaveringAudioProcessorEditor::GothicLookAndFeel::drawLabel (
    juce::Graphics& g,
    juce::Label& label)
{
    if (label.isBeingEdited())
        return;

    g.setColour (label.findColour (juce::Label::textColourId));
    g.setFont (getLabelFont (label));

    g.drawFittedText (
        label.getText(),
        label.getLocalBounds(),
        label.getJustificationType(),
        1);
}

//==============================================================================
// Central Display
//==============================================================================

WaveringAudioProcessorEditor::CentralDisplay::CentralDisplay (
    WaveringAudioProcessor& p)
    : processor (p)
{
    // Restore the last selected page from the plug-in state.
    currentPage = juce::jlimit (
        0,
        static_cast<int> (Page::Count) - 1,
        static_cast<int> (
            processor.apvts.state.getProperty ("displayPage", 0)));

    addAndMakeVisible (previousButton);
    addAndMakeVisible (nextButton);

    previousButton.setButtonText ("<");
    nextButton.setButtonText (">");

    previousButton.setColour (
        juce::TextButton::buttonColourId,
        juce::Colour (0xff260609));

    nextButton.setColour (
        juce::TextButton::buttonColourId,
        juce::Colour (0xff260609));

    previousButton.setColour (
        juce::TextButton::textColourOffId,
        juce::Colour (0xffff334f));

    nextButton.setColour (
        juce::TextButton::textColourOffId,
        juce::Colour (0xffff334f));

    previousButton.onClick = [this] { previousPage(); };
    nextButton.onClick = [this] { nextPage(); };
}

void WaveringAudioProcessorEditor::CentralDisplay::saveCurrentPage()
{
    processor.apvts.state.setProperty (
        "displayPage",
        currentPage,
        nullptr);
}

void WaveringAudioProcessorEditor::CentralDisplay::nextPage()
{
    const int count = static_cast<int> (Page::Count);

    currentPage = (currentPage + 1) % count;

    saveCurrentPage();
    repaint();
}

void WaveringAudioProcessorEditor::CentralDisplay::previousPage()
{
    const int count = static_cast<int> (Page::Count);

    currentPage = (currentPage + count - 1) % count;

    saveCurrentPage();
    repaint();
}

juce::String
WaveringAudioProcessorEditor::CentralDisplay::getPageName() const
{
    switch (static_cast<Page> (currentPage))
    {
        case Page::VuMeter:    return "VU METER";
        case Page::Scope:      return "OSCILLOSCOPE";
        case Page::Spectrum:   return "SPECTRUM";
        case Page::Distortion: return "DISTORTION";
        case Page::Waveguide:  return "WAVEGUIDE";
        default:               return "VU METER";
    }
}

float
WaveringAudioProcessorEditor::CentralDisplay::getParameterValue (
    const juce::String& parameterID) const noexcept
{
    const auto* parameter =
        processor.apvts.getRawParameterValue (parameterID);

    if (parameter == nullptr)
        return 0.0f;

    const float value = parameter->load();

    return std::isfinite (value) ? value : 0.0f;
}

void WaveringAudioProcessorEditor::CentralDisplay::resized()
{
    auto area = getLocalBounds();

    previousButton.setBounds (
        area.removeFromLeft (42).reduced (5, 35));

    nextButton.setBounds (
        area.removeFromRight (42).reduced (5, 35));
}

void WaveringAudioProcessorEditor::CentralDisplay::paint (
    juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    juce::ColourGradient screenGradient (
        juce::Colour (0xff100307),
        bounds.getX(), bounds.getY(),
        juce::Colour (0xff030303),
        bounds.getRight(), bounds.getBottom(),
        false);

    g.setGradientFill (screenGradient);
    g.fillRoundedRectangle (bounds, 8.0f);

    g.setColour (juce::Colour (0xff790018));
    g.drawRoundedRectangle (bounds.reduced (1.0f), 8.0f, 1.5f);

    g.setColour (juce::Colour (0xffff0033).withAlpha (0.07f));
    g.fillRoundedRectangle (bounds.reduced (5.0f), 5.0f);

    auto content = bounds.reduced (52.0f, 10.0f);

    g.setColour (juce::Colour (0xffff3355));
    g.setFont (juce::Font ("Georgia", 16.0f, juce::Font::bold));

    g.drawText (
        getPageName(),
        content.removeFromTop (27.0f).toNearestInt(),
        juce::Justification::centred,
        false);

    g.setColour (juce::Colour (0xff720018).withAlpha (0.8f));
    g.drawHorizontalLine (
        static_cast<int> (content.getY()),
        content.getX(),
        content.getRight());

    content.removeFromTop (7.0f);

    switch (static_cast<Page> (currentPage))
    {
        case Page::VuMeter:
            drawVuMeterPage (g, content);
            break;

        case Page::Scope:
            drawScopePage (g, content);
            break;

        case Page::Spectrum:
            drawSpectrumPage (g, content);
            break;

        case Page::Distortion:
            drawDistortionPage (g, content);
            break;

        case Page::Waveguide:
            drawWaveguidePage (g, content);
            break;

        default:
            drawVuMeterPage (g, content);
            break;
    }
}

//==============================================================================
// Analog VU Meter
//==============================================================================

void WaveringAudioProcessorEditor::CentralDisplay::drawAnalogMeter (
    juce::Graphics& g,
    juce::Rectangle<float> area,
    const juce::String& name,
    float level)
{
    g.setColour (juce::Colour (0xff17120e));
    g.fillRoundedRectangle (area, 5.0f);

    g.setColour (juce::Colour (0xff71604b));
    g.drawRoundedRectangle (area, 5.0f, 1.0f);

    auto face = area.reduced (7.0f, 6.0f);

    g.setColour (juce::Colour (0xffd8c8a7));
    g.fillRoundedRectangle (face, 3.0f);

    g.setColour (juce::Colour (0xff30271d));
    g.drawRoundedRectangle (face, 3.0f, 1.0f);

    const auto centre = juce::Point<float> (
        face.getCentreX(),
        face.getBottom() - 8.0f);

    const float radius = juce::jmax (
        10.0f,
        juce::jmin (face.getWidth() * 0.43f,
                    face.getHeight() * 0.77f));

    // Vintage meter scale: -24 dB to +6 dB.
    constexpr float minDb = -24.0f;
    constexpr float maxDb = 6.0f;

    auto dbToAngle = [] (float db)
    {
        const float proportion =
            (db - minDb) / (maxDb - minDb);

        return juce::MathConstants<float>::pi
            + proportion * juce::MathConstants<float>::pi;
    };

    g.setColour (juce::Colour (0xff30271d));

    for (int db = -24; db <= 6; db += 3)
    {
        const float angle = dbToAngle (static_cast<float> (db));

        const float innerRadius = radius * 0.78f;
        const float outerRadius = radius * 0.91f;

        const juce::Point<float> inner (
            centre.x + std::cos (angle) * innerRadius,
            centre.y + std::sin (angle) * innerRadius);

        const juce::Point<float> outer (
            centre.x + std::cos (angle) * outerRadius,
            centre.y + std::sin (angle) * outerRadius);

        g.drawLine (
            inner.x, inner.y,
            outer.x, outer.y,
            db % 6 == 0 ? 1.5f : 0.8f);

        if (db % 6 == 0)
        {
            const float labelRadius = radius * 0.62f;

            const float labelX =
                centre.x + std::cos (angle) * labelRadius - 10.0f;

            const float labelY =
                centre.y + std::sin (angle) * labelRadius - 6.0f;

            g.setFont (juce::Font ("Georgia", 9.0f, juce::Font::bold));

            g.drawText (
                juce::String (db),
                juce::Rectangle<float> (
                    labelX, labelY, 20.0f, 12.0f).toNearestInt(),
                juce::Justification::centred);
        }
    }

    // Red warning zone.
    const float warningStart = dbToAngle (0.0f);
    const float warningEnd = dbToAngle (6.0f);

    juce::Path warningArc;
    warningArc.addCentredArc (
        centre.x, centre.y,
        radius * 0.82f,
        radius * 0.82f,
        0.0f,
        warningStart,
        warningEnd,
        true);

    g.setColour (juce::Colour (0xffa52a24));
    g.strokePath (warningArc, juce::PathStrokeType (2.0f));

    const float safeLevel = juce::jlimit (0.0f, 1.0f, level);

    const float db = safeLevel > 0.000001f
        ? juce::jlimit (-24.0f, 6.0f,
                        20.0f * std::log10 (safeLevel))
        : -24.0f;

    const float needleAngle = dbToAngle (db);

    const juce::Point<float> needleEnd (
        centre.x + std::cos (needleAngle) * radius * 0.78f,
        centre.y + std::sin (needleAngle) * radius * 0.78f);

    g.setColour (juce::Colour (0xff8d101b));
    g.drawLine (
        centre.x, centre.y,
        needleEnd.x, needleEnd.y,
        2.0f);

    g.setColour (juce::Colour (0xff30271d));
    g.fillEllipse (
        centre.x - 4.0f,
        centre.y - 4.0f,
        8.0f,
        8.0f);

    g.setColour (juce::Colour (0xffd5c7a8));
    g.fillEllipse (
        centre.x - 1.5f,
        centre.y - 1.5f,
        3.0f,
        3.0f);

    g.setColour (juce::Colour (0xff30271d));
    g.setFont (juce::Font ("Georgia", 11.0f, juce::Font::bold));

    g.drawText (
        name,
        face.getX(),
        face.getY() + 2.0f,
        face.getWidth(),
        15.0f,
        juce::Justification::centred);
}

void WaveringAudioProcessorEditor::CentralDisplay::drawVuMeterPage (
    juce::Graphics& g,
    juce::Rectangle<float> area)
{
    WaveringAudioProcessor::VisualizationData data;
    processor.copyVisualizationData (data);

    float inputRms = 0.0f;
    float outputRms = 0.0f;

    if (data.numSamples > 0)
    {
        double inputSum = 0.0;
        double outputSum = 0.0;

        for (int i = 0; i < data.numSamples; ++i)
        {
            const float in =
                data.input[static_cast<size_t> (i)];

            const float out =
                data.output[static_cast<size_t> (i)];

            inputSum += static_cast<double> (in) * in;
            outputSum += static_cast<double> (out) * out;
        }

        inputRms = static_cast<float> (
            std::sqrt (inputSum / data.numSamples));

        outputRms = static_cast<float> (
            std::sqrt (outputSum / data.numSamples));
    }

    // Smooth meter movement.
    const float attack = 0.55f;
    const float release = 0.18f;

    const float inputCoefficient =
        inputRms > inputMeterLevel ? attack : release;

    const float outputCoefficient =
        outputRms > outputMeterLevel ? attack : release;

    inputMeterLevel +=
        (inputRms - inputMeterLevel) * inputCoefficient;

    outputMeterLevel +=
        (outputRms - outputMeterLevel) * outputCoefficient;

    const float gap = 12.0f;
    const float meterWidth = (area.getWidth() - gap) * 0.5f;
    const float meterHeight = area.getHeight() - 5.0f;

    drawAnalogMeter (
        g,
        { area.getX(), area.getY(), meterWidth, meterHeight },
        "INPUT",
        inputMeterLevel);

    drawAnalogMeter (
        g,
        { area.getX() + meterWidth + gap,
          area.getY(), meterWidth, meterHeight },
        "OUTPUT",
        outputMeterLevel);
}

//==============================================================================
// Waveform
//==============================================================================

void WaveringAudioProcessorEditor::CentralDisplay::drawWaveform (
    juce::Graphics& g,
    juce::Rectangle<float> area,
    const WaveringAudioProcessor::VisualizationData& data,
    bool showInput,
    bool showOutput)
{
    g.setColour (juce::Colour (0xff080808));
    g.fillRoundedRectangle (area, 4.0f);

    g.setColour (juce::Colour (0xff40202a));
    g.drawRoundedRectangle (area, 4.0f, 1.0f);

    const float centreY = area.getCentreY();

    g.setColour (juce::Colour (0xff54202a).withAlpha (0.7f));

    g.drawHorizontalLine (
        static_cast<int> (centreY),
        area.getX() + 3.0f,
        area.getRight() - 3.0f);

    for (int i = 1; i < 4; ++i)
    {
        const float x = area.getX()
            + area.getWidth() * static_cast<float> (i) / 4.0f;

        g.drawVerticalLine (
            static_cast<int> (x),
            area.getY() + 3.0f,
            area.getBottom() - 3.0f);
    }

    if (data.numSamples < 2)
    {
        g.setColour (juce::Colour (0xff999999));
        g.setFont (12.0f);

        g.drawText (
            "WAITING FOR AUDIO",
            area.toNearestInt(),
            juce::Justification::centred);

        return;
    }

    const int count = juce::jlimit (
        2,
        WaveringAudioProcessor::visualizationBufferSize,
        data.numSamples);

    auto drawSignal = [&] (
        const std::array<float,
            WaveringAudioProcessor::visualizationBufferSize>& samples,
        juce::Colour colour)
    {
        juce::Path path;

        for (int i = 0; i < count; ++i)
        {
            const float value = juce::jlimit (
                -1.0f, 1.0f,
                samples[static_cast<size_t> (i)]);

            const float x = area.getX()
                + area.getWidth() * static_cast<float> (i)
                / static_cast<float> (count - 1);

            const float y = centreY
                - value * area.getHeight() * 0.43f;

            if (i == 0)
                path.startNewSubPath (x, y);
            else
                path.lineTo (x, y);
        }

        g.setColour (colour.withAlpha (0.16f));
        g.strokePath (path, juce::PathStrokeType (5.0f));

        g.setColour (colour);
        g.strokePath (path, juce::PathStrokeType (1.5f));
    };

    if (showInput)
        drawSignal (data.input, juce::Colour (0xffe0b0b0));

    if (showOutput)
        drawSignal (data.output, juce::Colour (0xffff1744));
}

//==============================================================================
// Oscilloscope
//==============================================================================

void WaveringAudioProcessorEditor::CentralDisplay::drawScopePage (
    juce::Graphics& g,
    juce::Rectangle<float> area)
{
    WaveringAudioProcessor::VisualizationData data;
    processor.copyVisualizationData (data);

    drawWaveform (g, area.reduced (2.0f), data, true, true);

    g.setColour (juce::Colour (0xffdddddd));
    g.setFont (11.0f);

    g.drawText (
        "INPUT",
        area.getX() + 5.0f,
        area.getY() + 3.0f,
        55.0f,
        16.0f,
        juce::Justification::left);

    g.setColour (juce::Colour (0xffff1744));

    g.drawText (
        "OUTPUT",
        area.getRight() - 65.0f,
        area.getY() + 3.0f,
        60.0f,
        16.0f,
        juce::Justification::right);
}

//==============================================================================
// Spectrum
//==============================================================================

void WaveringAudioProcessorEditor::CentralDisplay::drawSpectrumPage (
    juce::Graphics& g,
    juce::Rectangle<float> area)
{
    WaveringAudioProcessor::VisualizationData data;
    processor.copyVisualizationData (data);

    g.setColour (juce::Colour (0xff090909));
    g.fillRoundedRectangle (area, 4.0f);

    g.setColour (juce::Colour (0xff54202a));
    g.drawRoundedRectangle (area, 4.0f, 1.0f);

    constexpr int fftSize = 256;
    constexpr int barCount = 48;

    if (data.numSamples < fftSize)
    {
        g.setColour (juce::Colour (0xffaaaaaa));
        g.setFont (12.0f);

        g.drawText (
            "WAITING FOR AUDIO DATA",
            area.toNearestInt(),
            juce::Justification::centred);

        return;
    }

    std::array<std::complex<float>, fftSize> fftData {};

    for (int i = 0; i < fftSize; ++i)
    {
        const int index = data.numSamples - fftSize + i;

        const float window = 0.5f - 0.5f * std::cos (
            juce::MathConstants<float>::twoPi
            * static_cast<float> (i)
            / static_cast<float> (fftSize - 1));

        fftData[static_cast<size_t> (i)] =
            std::complex<float> (
                data.output[static_cast<size_t> (index)] * window,
                0.0f);
    }

    // Bit-reversal permutation.
    unsigned int j = 0;

    for (unsigned int i = 1; i < fftSize; ++i)
    {
        unsigned int bit = fftSize >> 1;

        while ((j & bit) != 0)
        {
            j ^= bit;
            bit >>= 1;
        }

        j ^= bit;

        if (i < j)
            std::swap (
                fftData[static_cast<size_t> (i)],
                fftData[static_cast<size_t> (j)]);
    }

    // Iterative radix-2 FFT.
    for (int length = 2; length <= fftSize; length <<= 1)
    {
        const float angle =
            -juce::MathConstants<float>::twoPi
            / static_cast<float> (length);

        const std::complex<float> root (
            std::cos (angle),
            std::sin (angle));

        for (int start = 0; start < fftSize; start += length)
        {
            std::complex<float> factor (1.0f, 0.0f);

            const int halfLength = length / 2;

            for (int k = 0; k < halfLength; ++k)
            {
                const auto even =
                    fftData[static_cast<size_t> (start + k)];

                const auto odd =
                    fftData[static_cast<size_t> (
                        start + k + halfLength)] * factor;

                fftData[static_cast<size_t> (start + k)] =
                    even + odd;

                fftData[static_cast<size_t> (
                    start + k + halfLength)] = even - odd;

                factor *= root;
            }
        }
    }

    const float graphTop = area.getY() + 8.0f;
    const float graphBottom = area.getBottom() - 15.0f;
    const float graphHeight = graphBottom - graphTop;

    // Horizontal grid.
    g.setColour (juce::Colour (0xff332027));

    for (int i = 1; i < 4; ++i)
    {
        const float y = graphTop
            + graphHeight * static_cast<float> (i) / 4.0f;

        g.drawHorizontalLine (
            static_cast<int> (y),
            area.getX() + 5.0f,
            area.getRight() - 5.0f);
    }

    const float columnWidth =
        area.getWidth() / static_cast<float> (barCount);

    for (int i = 0; i < barCount; ++i)
    {
        // Logarithmic grouping of FFT bins.
        const float startRatio =
            static_cast<float> (i) / static_cast<float> (barCount);

        const float endRatio =
            static_cast<float> (i + 1) / static_cast<float> (barCount);

        const int firstBin = juce::jlimit (
            1, fftSize / 2 - 1,
            static_cast<int> (
                std::pow (static_cast<float> (fftSize / 2),
                          startRatio * startRatio)));

        const int lastBin = juce::jlimit (
            firstBin + 1, fftSize / 2,
            static_cast<int> (
                std::pow (static_cast<float> (fftSize / 2),
                          endRatio * endRatio)));

        float magnitude = 0.0f;

        for (int bin = firstBin; bin < lastBin; ++bin)
        {
            magnitude = juce::jmax (
                magnitude,
                std::abs (fftData[static_cast<size_t> (bin)]));
        }

        const float normalized = juce::jlimit (
            0.0f, 1.0f,
            magnitude * 0.045f);

        const float barHeight = normalized * graphHeight;

        const float barX =
            area.getX() + static_cast<float> (i) * columnWidth + 1.0f;

        const float barY = graphBottom - barHeight;

        const auto barBounds = juce::Rectangle<float> (
            barX,
            barY,
            juce::jmax (1.0f, columnWidth - 2.0f),
            barHeight);

        g.setColour (juce::Colour (0xffff1744).withAlpha (0.18f));
        g.fillRoundedRectangle (
            barBounds.expanded (1.0f, 1.0f),
            2.0f);

        g.setColour (juce::Colour (0xffff1744));
        g.fillRoundedRectangle (barBounds, 2.0f);
    }

    g.setColour (juce::Colour (0xffa9a0a0));
    g.setFont (10.0f);

    g.drawText (
        "LOW",
        area.getX() + 3.0f,
        graphBottom,
        35.0f,
        12.0f,
        juce::Justification::left);

    g.drawText (
        "HIGH",
        area.getRight() - 38.0f,
        graphBottom,
        35.0f,
        12.0f,
        juce::Justification::right);
}

//==============================================================================
// Distortion Display
//==============================================================================

void WaveringAudioProcessorEditor::CentralDisplay::drawDistortionPage (
    juce::Graphics& g,
    juce::Rectangle<float> area)
{
    g.setColour (juce::Colour (0xff080808));
    g.fillRoundedRectangle (area, 4.0f);

    g.setColour (juce::Colour (0xff54202a));
    g.drawRoundedRectangle (area, 4.0f, 1.0f);

    auto graph = area.reduced (12.0f, 10.0f);

    const float centreX = graph.getCentreX();
    const float centreY = graph.getCentreY();

    // Coordinate grid.
    g.setColour (juce::Colour (0xff392027));

    g.drawHorizontalLine (
        static_cast<int> (centreY),
        graph.getX(),
        graph.getRight());

    g.drawVerticalLine (
        static_cast<int> (centreX),
        graph.getY(),
        graph.getBottom());

    for (int i = 1; i < 4; ++i)
    {
        const float x = graph.getX()
            + graph.getWidth() * static_cast<float> (i) / 4.0f;

        const float y = graph.getY()
            + graph.getHeight() * static_cast<float> (i) / 4.0f;

        g.drawVerticalLine (
            static_cast<int> (x),
            graph.getY(),
            graph.getBottom());

        g.drawHorizontalLine (
            static_cast<int> (y),
            graph.getX(),
            graph.getRight());
    }

    const float drive = getParameterValue ("drive");
    const float bias = getParameterValue ("bias");
    const float body = getParameterValue ("body");

    const float driveAmount = 1.0f + drive * 0.85f;
    const float biasOffset = (bias - 5.0f) * 0.035f;
    const float bodyShape = 0.75f + body * 0.05f;

    juce::Path curve;

    constexpr int points = 160;

    for (int i = 0; i < points; ++i)
    {
        const float x = -1.0f
            + 2.0f * static_cast<float> (i)
            / static_cast<float> (points - 1);

        const float driven = x * driveAmount;

        const float shaped =
            std::tanh (driven * bodyShape) / std::tanh (driveAmount * bodyShape);

        const float y = juce::jlimit (
            -1.0f, 1.0f,
            shaped + biasOffset);

        const float screenX =
            centreX + x * graph.getWidth() * 0.48f;

        const float screenY =
            centreY - y * graph.getHeight() * 0.46f;

        if (i == 0)
            curve.startNewSubPath (screenX, screenY);
        else
            curve.lineTo (screenX, screenY);
    }

    g.setColour (juce::Colour (0xffff1744).withAlpha (0.17f));
    g.strokePath (curve, juce::PathStrokeType (7.0f));

    g.setColour (juce::Colour (0xffff1744));
    g.strokePath (curve, juce::PathStrokeType (2.0f));

    g.setColour (juce::Colour (0xffd0c8c8));
    g.setFont (10.0f);

    g.drawText (
        "INPUT",
        graph.getX(),
        graph.getBottom() - 13.0f,
        45.0f,
        12.0f,
        juce::Justification::left);

    g.drawText (
        "OUTPUT",
        graph.getRight() - 48.0f,
        graph.getY(),
        48.0f,
        12.0f,
        juce::Justification::right);
}

//==============================================================================
// Waveguide Display
//==============================================================================

void WaveringAudioProcessorEditor::CentralDisplay::drawWaveguidePage (
    juce::Graphics& g,
    juce::Rectangle<float> area)
{
    g.setColour (juce::Colour (0xff080808));
    g.fillRoundedRectangle (area, 4.0f);

    g.setColour (juce::Colour (0xff54202a));
    g.drawRoundedRectangle (area, 4.0f, 1.0f);

    auto graph = area.reduced (12.0f, 10.0f);

    const float rate =
        getParameterValue ("waveRate") * 0.1f;

    const float resonance =
        getParameterValue ("waveResonance") * 0.1f;

    const float feedback =
        getParameterValue ("waveFeedback") * 0.1f;

    const float damping =
        getParameterValue ("waveDamping") * 0.1f;

    const float character =
        getParameterValue ("waveCharacter") * 0.1f;

    const float centreY = graph.getCentreY();

    g.setColour (juce::Colour (0xff392027));

    g.drawHorizontalLine (
        static_cast<int> (centreY),
        graph.getX(),
        graph.getRight());

    for (int i = 1; i < 5; ++i)
    {
        const float x = graph.getX()
            + graph.getWidth() * static_cast<float> (i) / 5.0f;

        g.drawVerticalLine (
            static_cast<int> (x),
            graph.getY(),
            graph.getBottom());
    }

    juce::Path wave;

    constexpr int points = 180;

    const float cycles =
        1.0f + rate * 7.0f;

    const float decay =
        0.18f + feedback * 0.72f;

    const float amplitude =
        0.18f + resonance * 0.72f;

    const float phaseOffset =
        character * juce::MathConstants<float>::pi;

    for (int i = 0; i < points; ++i)
    {
        const float t =
            static_cast<float> (i)
            / static_cast<float> (points - 1);

        const float x =
            graph.getX() + t * graph.getWidth();

        const float envelope =
            std::exp (-t * (1.0f - decay) * 2.5f);

        const float fundamental =
            std::sin (
                t * cycles * juce::MathConstants<float>::twoPi
                + phaseOffset);

        const float secondary =
            0.35f * std::sin (
                t * cycles * 2.0f
                * juce::MathConstants<float>::twoPi);

        const float value =
            (fundamental + secondary * character)
            * envelope
            * amplitude
            * (1.0f - damping * 0.35f);

        const float y =
            centreY - value * graph.getHeight() * 0.43f;

        if (i == 0)
            wave.startNewSubPath (x, y);
        else
            wave.lineTo (x, y);
    }

    g.setColour (juce::Colour (0xffff1744).withAlpha (0.16f));
    g.strokePath (wave, juce::PathStrokeType (7.0f));

    g.setColour (juce::Colour (0xffff1744));
    g.strokePath (wave, juce::PathStrokeType (1.8f));

    g.setColour (juce::Colour (0xffd0c8c8));
    g.setFont (10.0f);

    g.drawText (
        "WAVEGUIDE RESPONSE",
        graph.getX(),
        graph.getY(),
        graph.getWidth(),
        13.0f,
        juce::Justification::centred);
}

//==============================================================================
// Editor Constructor
//==============================================================================

WaveringAudioProcessorEditor::WaveringAudioProcessorEditor (
    WaveringAudioProcessor& p)
    : AudioProcessorEditor (&p),
      centralDisplay (p)
{
    setLookAndFeel (&gothicLF);
    setOpaque (true);

    addAndMakeVisible (centralDisplay);

    auto setupKnob = [this] (PremiumKnob& knob)
    {
        knob.setSliderStyle (
            juce::Slider::RotaryHorizontalVerticalDrag);

        knob.setTextBoxStyle (
            juce::Slider::TextBoxBelow,
            false,
            58,
            20);

        knob.setColour (
            juce::Slider::textBoxTextColourId,
            gothicLF.textSilver);

        knob.setColour (
            juce::Slider::textBoxBackgroundColourId,
            juce::Colour (0xff090909));

        knob.setColour (
            juce::Slider::textBoxOutlineColourId,
            gothicLF.bloodRed);

        knob.setLookAndFeel (&gothicLF);
        addAndMakeVisible (knob);
    };

    auto setupLabel = [this] (
        GothicLabel& label,
        const juce::String& text)
    {
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);

        label.setColour (
            juce::Label::textColourId,
            gothicLF.textSilver);

        label.setLookAndFeel (&gothicLF);
        addAndMakeVisible (label);
    };

    // Distortion controls.
    setupKnob (driveKnob);
    setupLabel (driveLbl, "DRIVE");

    driveAtt.reset (
        new juce::AudioProcessorValueTreeState::SliderAttachment (
            p.apvts, "drive", driveKnob));

    setupKnob (toneKnob);
    setupLabel (toneLbl, "TONE");

    toneAtt.reset (
        new juce::AudioProcessorValueTreeState::SliderAttachment (
            p.apvts, "tone", toneKnob));

    setupKnob (biasKnob);
    setupLabel (biasLbl, "BIAS");

    biasAtt.reset (
        new juce::AudioProcessorValueTreeState::SliderAttachment (
            p.apvts, "bias", biasKnob));

    setupKnob (bodyKnob);
    setupLabel (bodyLbl, "BODY");

    bodyAtt.reset (
        new juce::AudioProcessorValueTreeState::SliderAttachment (
            p.apvts, "body", bodyKnob));

    setupKnob (mixKnob);
    setupLabel (mixLbl, "MIX");

    mixAtt.reset (
        new juce::AudioProcessorValueTreeState::SliderAttachment (
            p.apvts, "mix", mixKnob));

    addAndMakeVisible (distOnBtn);

    distOnBtn.setButtonText ("DISTORTION  ON");
    distOnBtn.setClickingTogglesState (true);

    distOnBtn.setColour (
        juce::TextButton::buttonColourId,
        gothicLF.graphite);

    distOnBtn.setColour (
        juce::TextButton::buttonOnColourId,
        gothicLF.neonRed);

    distOnAtt.reset (
        new juce::AudioProcessorValueTreeState::ButtonAttachment (
            p.apvts, "distortionEnabled", distOnBtn));

    // Waveguide controls.
    setupKnob (rateKnob);
    setupLabel (rateLbl, "RATE");

    rateAtt.reset (
        new juce::AudioProcessorValueTreeState::SliderAttachment (
            p.apvts, "waveRate", rateKnob));

    setupKnob (resKnob);
    setupLabel (resLbl, "RESONANCE");

    resAtt.reset (
        new juce::AudioProcessorValueTreeState::SliderAttachment (
            p.apvts, "waveResonance", resKnob));

    setupKnob (fbKnob);
    setupLabel (fbLbl, "FEEDBACK");

    fbAtt.reset (
        new juce::AudioProcessorValueTreeState::SliderAttachment (
            p.apvts, "waveFeedback", fbKnob));

    setupKnob (dampKnob);
    setupLabel (dampLbl, "DAMPING");

    dampAtt.reset (
        new juce::AudioProcessorValueTreeState::SliderAttachment (
            p.apvts, "waveDamping", dampKnob));

    setupKnob (charKnob);
    setupLabel (charLbl, "CHARACTER");

    charAtt.reset (
        new juce::AudioProcessorValueTreeState::SliderAttachment (
            p.apvts, "waveCharacter", charKnob));

    setupKnob (waveMixKnob);
    setupLabel (waveMixLbl, "WAVE MIX");

    waveMixAtt.reset (
        new juce::AudioProcessorValueTreeState::SliderAttachment (
            p.apvts, "waveMix", waveMixKnob));

    addAndMakeVisible (waveOnBtn);

    waveOnBtn.setButtonText ("WAVEGUIDE  ON");
    waveOnBtn.setClickingTogglesState (true);

    waveOnBtn.setColour (
        juce::TextButton::buttonColourId,
        gothicLF.graphite);

    waveOnBtn.setColour (
        juce::TextButton::buttonOnColourId,
        gothicLF.neonRed);

    waveOnAtt.reset (
        new juce::AudioProcessorValueTreeState::ButtonAttachment (
            p.apvts, "waveguideEnabled", waveOnBtn));

    // Main title.
    addAndMakeVisible (titleLbl);

    titleLbl.setText (
        "WAVERING DISTORTION MOD2",
        juce::dontSendNotification);

    titleLbl.setFont (
        juce::Font ("Georgia", 22.0f, juce::Font::bold));

    titleLbl.setJustificationType (
        juce::Justification::centred);

    titleLbl.setColour (
        juce::Label::textColourId,
        gothicLF.neonRed);

    titleLbl.setLookAndFeel (&gothicLF);

    setSize (1000, 760);

    startTimerHz (30);
}

//==============================================================================
// Destructor
//==============================================================================

WaveringAudioProcessorEditor::~WaveringAudioProcessorEditor()
{
    stopTimer();

    driveAtt.reset();
    toneAtt.reset();
    biasAtt.reset();
    bodyAtt.reset();
    mixAtt.reset();

    rateAtt.reset();
    resAtt.reset();
    fbAtt.reset();
    dampAtt.reset();
    charAtt.reset();
    waveMixAtt.reset();

    distOnAtt.reset();
    waveOnAtt.reset();

    driveKnob.setLookAndFeel (nullptr);
    toneKnob.setLookAndFeel (nullptr);
    biasKnob.setLookAndFeel (nullptr);
    bodyKnob.setLookAndFeel (nullptr);
    mixKnob.setLookAndFeel (nullptr);

    rateKnob.setLookAndFeel (nullptr);
    resKnob.setLookAndFeel (nullptr);
    fbKnob.setLookAndFeel (nullptr);
    dampKnob.setLookAndFeel (nullptr);
    charKnob.setLookAndFeel (nullptr);
    waveMixKnob.setLookAndFeel (nullptr);

    driveLbl.setLookAndFeel (nullptr);
    toneLbl.setLookAndFeel (nullptr);
    biasLbl.setLookAndFeel (nullptr);
    bodyLbl.setLookAndFeel (nullptr);
    mixLbl.setLookAndFeel (nullptr);

    rateLbl.setLookAndFeel (nullptr);
    resLbl.setLookAndFeel (nullptr);
    fbLbl.setLookAndFeel (nullptr);
    dampLbl.setLookAndFeel (nullptr);
    charLbl.setLookAndFeel (nullptr);
    waveMixLbl.setLookAndFeel (nullptr);

    titleLbl.setLookAndFeel (nullptr);

    setLookAndFeel (nullptr);
}

//==============================================================================
// Unified Chassis
//==============================================================================

void WaveringAudioProcessorEditor::paint (juce::Graphics& g)
{
    juce::ColourGradient background (
        juce::Colour (0xff050505),
        0.0f, 0.0f,
        juce::Colour (0xff202020),
        0.0f, static_cast<float> (getHeight()),
        false);

    g.setGradientFill (background);
    g.fillAll();

    auto body = controlArea.toFloat();

    juce::ColourGradient bodyGradient (
        juce::Colour (0xff343434),
        body.getX(), body.getY(),
        juce::Colour (0xff101010),
        body.getX(), body.getBottom(),
        false);

    g.setGradientFill (bodyGradient);
    g.fillRoundedRectangle (body, 12.0f);

    g.setColour (gothicLF.bloodRed.withAlpha (0.85f));
    g.drawRoundedRectangle (body, 12.0f, 1.6f);

    g.setColour (juce::Colours::white.withAlpha (0.045f));
    g.drawRoundedRectangle (body.reduced (3.0f), 10.0f, 1.0f);

    // One continuous chassis, with two functional zones.
    auto dividerX = distortionArea.getRight()
        + (waveguideArea.getX() - distortionArea.getRight()) / 2;

    g.setColour (juce::Colour (0xff080808));
    g.drawVerticalLine (
        dividerX,
        static_cast<float> (controlArea.getY() + 42),
        static_cast<float> (controlArea.getBottom() - 12));

    g.setColour (juce::Colour (0xff6d1826).withAlpha (0.8f));
    g.drawVerticalLine (
        dividerX + 1,
        static_cast<float> (controlArea.getY() + 42),
        static_cast<float> (controlArea.getBottom() - 12));

    auto drawSectionTitle = [&g] (
        juce::Rectangle<int> area,
        const juce::String& heading)
    {
        auto titleArea = area.reduced (8, 0).removeFromTop (32);

        g.setColour (juce::Colour (0xffff1744));
        g.setFont (juce::Font ("Georgia", 15.0f, juce::Font::bold));

        g.drawFittedText (
            heading,
            titleArea,
            juce::Justification::centred,
            1);

        g.setColour (juce::Colour (0xff850018).withAlpha (0.8f));

        g.drawHorizontalLine (
            titleArea.getBottom(),
            static_cast<float> (area.getX() + 12),
            static_cast<float> (area.getRight() - 12));
    };

    drawSectionTitle (distortionArea, "I  /  DISTORTION");
    drawSectionTitle (waveguideArea, "II  /  WAVEGUIDE");

    // Recessed display bezel.
    auto screenFrame = displayArea.toFloat().expanded (7.0f, 7.0f);

    g.setColour (juce::Colour (0xff080808));
    g.fillRoundedRectangle (screenFrame, 12.0f);

    juce::ColourGradient bezelGradient (
        juce::Colour (0xff777777),
        screenFrame.getX(), screenFrame.getY(),
        juce::Colour (0xff151515),
        screenFrame.getRight(), screenFrame.getBottom(),
        false);

    g.setGradientFill (bezelGradient);
    g.drawRoundedRectangle (screenFrame, 12.0f, 2.0f);

    g.setColour (juce::Colour (0xff050505));
    g.drawRoundedRectangle (screenFrame.reduced (3.0f), 9.0f, 1.0f);

    auto drawScrew = [&g] (float x, float y)
    {
        g.setColour (juce::Colours::black);
        g.fillEllipse (x - 5.0f, y - 5.0f, 10.0f, 10.0f);

        g.setColour (juce::Colour (0xff777777));
        g.drawEllipse (x - 4.0f, y - 4.0f, 8.0f, 8.0f, 1.0f);

        g.setColour (juce::Colour (0xffaaaaaa));
        g.drawLine (x - 2.0f, y, x + 2.0f, y, 1.0f);
    };

    drawScrew (10.0f, 10.0f);
    drawScrew (
        static_cast<float> (getWidth() - 10),
        10.0f);

    drawScrew (
        10.0f,
        static_cast<float> (getHeight() - 10));

    drawScrew (
        static_cast<float> (getWidth() - 10),
        static_cast<float> (getHeight() - 10));
}

//==============================================================================
// Layout
//==============================================================================

void WaveringAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds().reduced (18, 8);

    auto header = bounds.removeFromTop (42);
    titleLbl.setBounds (header);

    bounds.removeFromTop (12);

    displayArea = bounds.removeFromTop (220);
    centralDisplay.setBounds (displayArea);

    bounds.removeFromTop (18);

    controlArea = bounds;

    auto controls = controlArea.reduced (8, 8);

    const int gap = 10;
    const int panelWidth = (controls.getWidth() - gap) / 2;

    distortionArea = controls.removeFromLeft (panelWidth);
    controls.removeFromLeft (gap);
    waveguideArea = controls;

    auto layoutControls = [] (
        juce::Rectangle<int> panel,
        int controlCount,
        juce::Slider** sliders,
        juce::Label** labels,
        juce::TextButton& button)
    {
        auto content = panel.reduced (8, 38);

        auto buttonArea = content.removeFromBottom (32);
        button.setBounds (buttonArea.reduced (5, 2));

        content.removeFromBottom (5);

        auto labelRow = content.removeFromTop (22);
        auto knobRow = content;

        const int columnWidth =
            juce::jmax (1, content.getWidth() / controlCount);

        for (int i = 0; i < controlCount; ++i)
        {
            const int x =
                content.getX() + i * columnWidth;

            auto cell = juce::Rectangle<int> (
                x,
                knobRow.getY(),
                columnWidth,
                knobRow.getHeight());

            auto labelCell = juce::Rectangle<int> (
                labelRow.getX() + i * columnWidth,
                labelRow.getY(),
                columnWidth,
                labelRow.getHeight());

            labels[i]->setBounds (
                labelCell.reduced (1, 0));

            const int knobWidth = juce::jmax (
                44,
                juce::jmin (76, columnWidth - 4));

            const int knobHeight = juce::jmin (
                112,
                knobRow.getHeight());

            sliders[i]->setBounds (
                cell.getCentreX() - knobWidth / 2,
                knobRow.getY() + 1,
                knobWidth,
                knobHeight);
        }
    };

    juce::Slider* distortionSliders[] =
    {
        &driveKnob,
        &toneKnob,
        &biasKnob,
        &bodyKnob,
        &mixKnob
    };

    juce::Label* distortionLabels[] =
    {
        &driveLbl,
        &toneLbl,
        &biasLbl,
        &bodyLbl,
        &mixLbl
    };

    layoutControls (
        distortionArea,
        5,
        distortionSliders,
        distortionLabels,
        distOnBtn);

    juce::Slider* waveguideSliders[] =
    {
        &rateKnob,
        &resKnob,
        &fbKnob,
        &dampKnob,
        &charKnob,
        &waveMixKnob
    };

    juce::Label* waveguideLabels[] =
    {
        &rateLbl,
        &resLbl,
        &fbLbl,
        &dampLbl,
        &charLbl,
        &waveMixLbl
    };

    layoutControls (
        waveguideArea,
        6,
        waveguideSliders,
        waveguideLabels,
        waveOnBtn);
}

//==============================================================================
// Timer
//==============================================================================

void WaveringAudioProcessorEditor::timerCallback()
{
    centralDisplay.repaint();
    repaint();
}
