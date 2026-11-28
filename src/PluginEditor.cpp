
#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <algorithm>
#include <cmath>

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
    auto bounds = juce::Rectangle<float> (
        static_cast<float> (x),
        static_cast<float> (y),
        static_cast<float> (width),
        static_cast<float> (height)).reduced (3.0f);

    const float radius = juce::jmin (
        bounds.getWidth(), bounds.getHeight()) * 0.5f;

    const auto centre = bounds.getCentre();

    const float angle = rotaryStartAngle
        + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const float ringRadius = radius * 0.91f;
    const float lineWidth = juce::jmax (2.0f, radius * 0.09f);

    g.setColour (juce::Colours::black);
    g.fillEllipse (bounds);

    juce::ColourGradient rim (
        juce::Colour (0xff777777), centre.x, bounds.getY(),
        juce::Colour (0xff111111), centre.x, bounds.getBottom(),
        false);

    g.setGradientFill (rim);
    g.fillEllipse (bounds.reduced (1.0f));

    juce::Path backgroundArc;
    backgroundArc.addCentredArc (
        centre.x, centre.y,
        ringRadius, ringRadius,
        0.0f,
        rotaryStartAngle, rotaryEndAngle,
        true);

    g.setColour (juce::Colour (0xff292929));
    g.strokePath (backgroundArc,
        juce::PathStrokeType (lineWidth));

    juce::Path valueArc;
    valueArc.addCentredArc (
        centre.x, centre.y,
        ringRadius, ringRadius,
        0.0f,
        rotaryStartAngle, angle,
        true);

    g.setColour (neonRed.withAlpha (0.12f));
    g.strokePath (valueArc,
        juce::PathStrokeType (lineWidth + 9.0f));

    g.setColour (bloodRed.withAlpha (0.65f));
    g.strokePath (valueArc,
        juce::PathStrokeType (lineWidth + 3.0f));

    g.setColour (neonRed);
    g.strokePath (valueArc,
        juce::PathStrokeType (lineWidth));

    auto knobBounds = bounds.reduced (radius * 0.30f);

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
            angle - juce::MathConstants<float>::halfPi)
            * radius * 0.52f,
        centre.y + std::sin (
            angle - juce::MathConstants<float>::halfPi)
            * radius * 0.52f);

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

void WaveringAudioProcessorEditor::CentralDisplay::nextPage()
{
    const int count = static_cast<int> (Page::Count);
    currentPage = (currentPage + 1) % count;
    repaint();
}

void WaveringAudioProcessorEditor::CentralDisplay::previousPage()
{
    const int count = static_cast<int> (Page::Count);
    currentPage = (currentPage + count - 1) % count;
    repaint();
}

juce::String
WaveringAudioProcessorEditor::CentralDisplay::getPageName() const
{
    switch (static_cast<Page> (currentPage))
    {
        case Page::Main:       return "MAIN";
        case Page::Scope:      return "OSCILLOSCOPE";
        case Page::Spectrum:   return "SPECTRUM";
        case Page::Distortion: return "DISTORTION";
        case Page::Waveguide:  return "WAVEGUIDE";
        case Page::System:     return "SYSTEM";
        case Page::VuMeter:    return "VU METER";
        default:               return "MAIN";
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

    g.setColour (juce::Colour (0xffff0033).withAlpha (0.08f));
    g.fillRoundedRectangle (bounds.reduced (5.0f), 5.0f);

    auto content = bounds.reduced (55.0f, 12.0f);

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

    content.removeFromTop (8.0f);

    switch (static_cast<Page> (currentPage))
    {
        case Page::Main:
            drawMainPage (g, content);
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

        case Page::System:
            drawSystemPage (g, content);
            break;

        case Page::VuMeter:
            drawVuMeterPage (g, content);
            break;

        default:
            drawMainPage (g, content);
            break;
    }
}

//==============================================================================
// Main Page
//==============================================================================

void WaveringAudioProcessorEditor::CentralDisplay::drawMainPage (
    juce::Graphics& g,
    juce::Rectangle<float> area)
{
    const bool distortionOn =
        getParameterValue ("distortionEnabled") > 0.5f;

    const bool waveguideOn =
        getParameterValue ("waveguideEnabled") > 0.5f;

    auto drawStatus = [&g] (
        juce::Rectangle<float> box,
        const juce::String& name,
        bool enabled)
    {
        g.setColour (juce::Colour (0xff242020));
        g.fillRoundedRectangle (box, 5.0f);

        g.setColour (
            enabled ? juce::Colour (0xffff1744)
                    : juce::Colour (0xff666666));

        g.drawRoundedRectangle (box, 5.0f, 1.2f);

        g.setFont (juce::Font ("Georgia", 13.0f, juce::Font::bold));
        g.drawText (
            name,
            box.removeFromTop (box.getHeight() * 0.55f),
            juce::Justification::centred);

        g.setFont (juce::Font (12.0f, juce::Font::bold));
        g.drawText (
            enabled ? "ACTIVE" : "BYPASS",
            box,
            juce::Justification::centred);
    };

    const float gap = 14.0f;
    const float boxWidth = (area.getWidth() - gap) * 0.5f;

    drawStatus (
        { area.getX(), area.getY(), boxWidth, 58.0f },
        "DISTORTION",
        distortionOn);

    drawStatus (
        { area.getX() + boxWidth + gap, area.getY(), boxWidth, 58.0f },
        "WAVEGUIDE",
        waveguideOn);

    auto info = area.withY (area.getY() + 70.0f);

    g.setColour (juce::Colour (0xffcccccc));
    g.setFont (juce::Font (12.0f));

    g.drawText (
        "DRIVE  " + juce::String (getParameterValue ("drive"), 2)
        + "       TONE  " + juce::String (getParameterValue ("tone"), 2)
        + "       MIX  " + juce::String (getParameterValue ("mix"), 2),
        info.removeFromTop (22.0f),
        juce::Justification::centred);

    g.drawText (
        "RATE  " + juce::String (getParameterValue ("waveRate"), 2)
        + "       RESONANCE  "
        + juce::String (getParameterValue ("waveResonance"), 2)
        + "       FEEDBACK  "
        + juce::String (getParameterValue ("waveFeedback"), 2),
        info.removeFromTop (22.0f),
        juce::Justification::centred);

    g.setColour (juce::Colour (0xffff3355));
    g.drawText (
        "HUNTERICE RECORDS",
        info,
        juce::Justification::centred);
}

//==============================================================================
// Waveform Drawing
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
                -1.0f, 1.0f, samples[static_cast<size_t> (i)]);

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
// Scope Page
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
// Spectrum Page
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

    if (data.numSamples < 256)
    {
        g.setColour (juce::Colour (0xffaaaaaa));
        g.setFont (12.0f);
        g.drawText (
            "WAITING FOR AUDIO DATA",
            area.toNearestInt(),
            juce::Justification::centred);
        return;
    }

    constexpr int fftSize = 256;
    constexpr int barCount = 48;

    std::array<float, barCount> magnitudes {};

    for (int k = 1; k <= barCount; ++k)
    {
        double real = 0.0;
        double imaginary = 0.0;

        for (int n = 0; n < fftSize; ++n)
        {
            const int index = data.numSamples - fftSize + n;

            const float window =
                0.5f - 0.5f * std::cos (
                    juce::MathConstants<float>::twoPi
                    * static_cast<float> (n)
                    / static_cast<float> (fftSize - 1));

            const float sample =
                data.output[static_cast<size_t> (index)] * window;

            const double phase =
                juce::MathConstants<double>::twoPi
                * static_cast<double> (k)
                * static_cast<double> (n)
                / static_cast<double> (fftSize);

            real += static_cast<double> (sample) * std::cos (phase);
            imaginary -= static_cast<double> (sample) * std::sin (phase);
        }

        const double magnitude =
            std::sqrt (real * real + imaginary * imaginary)
            / static_cast<double> (fftSize);

        magnitudes[static_cast<size_t> (k - 1)] =
            static_cast<float> (magnitude);
    }

    const float gap = 2.0f;
    const float barWidth =
        (area.getWidth() - gap * static_cast<float> (barCount - 1))
        / static_cast<float> (barCount);

    for (int i = 0; i < barCount; ++i)
    {
        const float magnitude =
            magnitudes[static_cast<size_t> (i)];

        const float normalized = juce::jlimit (
            0.0f, 1.0f,
            std::log10 (1.0f + magnitude * 100.0f) / 2.0f);

        const float barHeight =
            normalized * (area.getHeight() - 18.0f);

        const float x = area.getX()
            + static_cast<float> (i) * (barWidth + gap);

        auto bar = juce::Rectangle<float> (
            x,
            area.getBottom() - barHeight,
            barWidth,
            barHeight);

        g.setColour (
            juce::Colour (0xffff1744).withAlpha (0.25f));

        g.fillRoundedRectangle (bar.expanded (1.0f), 1.5f);

        g.setColour (juce::Colour (0xffff1744));
        g.fillRoundedRectangle (bar, 1.5f);
    }

    g.setColour (juce::Colour (0xffbbbbbb));
    g.setFont (10.0f);

    g.drawText (
        "LIVE OUTPUT SPECTRUM  /  256-POINT DFT",
        area.getX() + 4.0f,
        area.getY() + 2.0f,
        area.getWidth() - 8.0f,
        14.0f,
        juce::Justification::centred);
}

//==============================================================================
// Distortion Page
//==============================================================================

void WaveringAudioProcessorEditor::CentralDisplay::drawDistortionPage (
    juce::Graphics& g,
    juce::Rectangle<float> area)
{
    const int mode = juce::jlimit (
        0,
        4,
        juce::roundToInt (getParameterValue ("distortionMode")));

    const juce::StringArray modes {
        "DRIVE", "OVERDRIVE", "DISTORTION", "FUZZ", "HARD CLIP"
    };

    g.setColour (juce::Colour (0xffcccccc));
    g.setFont (13.0f);

    g.drawText (
        "ALGORITHM: " + modes[mode],
        area.removeFromTop (27.0f).toNearestInt(),
        juce::Justification::centred);

    const juce::String values =
        "DRIVE  " + juce::String (getParameterValue ("drive"), 2)
        + "     TONE  " + juce::String (getParameterValue ("tone"), 2)
        + "     BIAS  " + juce::String (getParameterValue ("bias"), 2)
        + "     BODY  " + juce::String (getParameterValue ("body"), 2)
        + "     MIX  " + juce::String (getParameterValue ("mix"), 2);

    g.setColour (juce::Colour (0xffff3355));
    g.setFont (12.0f);

    g.drawFittedText (
        values,
        area.toNearestInt(),
        juce::Justification::centred,
        2);
}

//==============================================================================
// Waveguide Page
//==============================================================================

void WaveringAudioProcessorEditor::CentralDisplay::drawWaveguidePage (
    juce::Graphics& g,
    juce::Rectangle<float> area)
{
    const juce::String values =
        "RATE       " + juce::String (getParameterValue ("waveRate"), 2)
        + "\nRESONANCE  "
        + juce::String (getParameterValue ("waveResonance"), 2)
        + "\nFEEDBACK   "
        + juce::String (getParameterValue ("waveFeedback"), 2)
        + "\nDAMPING    "
        + juce::String (getParameterValue ("waveDamping"), 2)
        + "\nCHARACTER  "
        + juce::String (getParameterValue ("waveCharacter"), 2)
        + "\nMIX        "
        + juce::String (getParameterValue ("waveMix"), 2);

    g.setColour (juce::Colour (0xffff3355));
    g.setFont (juce::Font ("Georgia", 13.0f, juce::Font::bold));

    g.drawFittedText (
        values,
        area.toNearestInt(),
        juce::Justification::centred,
        6);
}

//==============================================================================
// System Page
//==============================================================================

void WaveringAudioProcessorEditor::CentralDisplay::drawSystemPage (
    juce::Graphics& g,
    juce::Rectangle<float> area)
{
    g.setColour (juce::Colour (0xffcccccc));
    g.setFont (13.0f);

    const juce::String status =
        "HUNTERICE RECORDS\n"
        "WAVERING DISTORTION MOD2\n\n"
        "AUDIO ENGINE: ACTIVE\n"
        "DSP: DISTORTION + WAVEGUIDE\n"
        "VISUALIZATION: ATOMIC SAMPLE BUFFER\n"
        "DISPLAY REFRESH: 30 Hz\n"
        "AUDIO THREAD: NOT BLOCKED BY DISPLAY";

    g.drawFittedText (
        status,
        area.toNearestInt(),
        juce::Justification::centred,
        8);
}

//==============================================================================
// VU Meter Page
//==============================================================================

void WaveringAudioProcessorEditor::CentralDisplay::drawVuMeterPage (
    juce::Graphics& g,
    juce::Rectangle<float> area)
{
    WaveringAudioProcessor::VisualizationData data;
    processor.copyVisualizationData (data);

    float inputPeak = 0.0f;
    float outputPeak = 0.0f;

    for (int i = 0; i < data.numSamples; ++i)
    {
        inputPeak = juce::jmax (
            inputPeak,
            std::abs (data.input[static_cast<size_t> (i)]));

        outputPeak = juce::jmax (
            outputPeak,
            std::abs (data.output[static_cast<size_t> (i)]));
    }

    auto drawMeter = [&g] (
        juce::Rectangle<float> bounds,
        const juce::String& name,
        float peak)
    {
        g.setColour (juce::Colour (0xff222222));
        g.fillRoundedRectangle (bounds, 4.0f);

        g.setColour (juce::Colour (0xff555555));
        g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

        auto bar = bounds.reduced (5.0f);
        bar.removeFromRight (
            bar.getWidth() * (1.0f - juce::jlimit (0.0f, 1.0f, peak)));

        g.setColour (juce::Colour (0xffff1744));
        g.fillRoundedRectangle (bar, 3.0f);

        g.setColour (juce::Colour (0xffeeeeee));
        g.setFont (12.0f);
        g.drawText (
            name,
            bounds.getX(),
            bounds.getY() - 18.0f,
            bounds.getWidth(),
            16.0f,
            juce::Justification::centred);

        const float db = peak > 0.000001f
            ? 20.0f * std::log10 (peak)
            : -120.0f;

        g.drawText (
            juce::String (db, 1) + " dB",
            bounds,
            juce::Justification::centred);
    };

    const float meterWidth = area.getWidth() * 0.38f;

    drawMeter (
        { area.getX() + 8.0f, area.getCentreY() - 15.0f,
          meterWidth, 30.0f },
        "INPUT PEAK",
        inputPeak);

    drawMeter (
        { area.getRight() - meterWidth - 8.0f,
          area.getCentreY() - 15.0f,
          meterWidth, 30.0f },
        "OUTPUT PEAK",
        outputPeak);

    g.setColour (juce::Colour (0xffaaaaaa));
    g.setFont (10.0f);

    g.drawText (
        "MONO SUM PEAK HISTORY",
        area.getX(),
        area.getBottom() - 18.0f,
        area.getWidth(),
        14.0f,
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
    driveAtt.reset (new juce::AudioProcessorValueTreeState::SliderAttachment (
        p.apvts, "drive", driveKnob));

    setupKnob (toneKnob);
    setupLabel (toneLbl, "TONE");
    toneAtt.reset (new juce::AudioProcessorValueTreeState::SliderAttachment (
        p.apvts, "tone", toneKnob));

    setupKnob (biasKnob);
    setupLabel (biasLbl, "BIAS");
    biasAtt.reset (new juce::AudioProcessorValueTreeState::SliderAttachment (
        p.apvts, "bias", biasKnob));

    setupKnob (bodyKnob);
    setupLabel (bodyLbl, "BODY");
    bodyAtt.reset (new juce::AudioProcessorValueTreeState::SliderAttachment (
        p.apvts, "body", bodyKnob));

    setupKnob (mixKnob);
    setupLabel (mixLbl, "MIX");
    mixAtt.reset (new juce::AudioProcessorValueTreeState::SliderAttachment (
        p.apvts, "mix", mixKnob));

    addAndMakeVisible (distOnBtn);
    distOnBtn.setButtonText ("DISTORTION  ON");
    distOnBtn.setClickingTogglesState (true);
    distOnBtn.setColour (
        juce::TextButton::buttonColourId, gothicLF.graphite);
    distOnBtn.setColour (
        juce::TextButton::buttonOnColourId, gothicLF.neonRed);

    distOnAtt.reset (
        new juce::AudioProcessorValueTreeState::ButtonAttachment (
            p.apvts, "distortionEnabled", distOnBtn));

    // Waveguide controls.
    setupKnob (rateKnob);
    setupLabel (rateLbl, "RATE");
    rateAtt.reset (new juce::AudioProcessorValueTreeState::SliderAttachment (
        p.apvts, "waveRate", rateKnob));

    setupKnob (resKnob);
    setupLabel (resLbl, "RESONANCE");
    resAtt.reset (new juce::AudioProcessorValueTreeState::SliderAttachment (
        p.apvts, "waveResonance", resKnob));

    setupKnob (fbKnob);
    setupLabel (fbLbl, "FEEDBACK");
    fbAtt.reset (new juce::AudioProcessorValueTreeState::SliderAttachment (
        p.apvts, "waveFeedback", fbKnob));

    setupKnob (dampKnob);
    setupLabel (dampLbl, "DAMPING");
    dampAtt.reset (new juce::AudioProcessorValueTreeState::SliderAttachment (
        p.apvts, "waveDamping", dampKnob));

    setupKnob (charKnob);
    setupLabel (charLbl, "CHARACTER");
    charAtt.reset (new juce::AudioProcessorValueTreeState::SliderAttachment (
        p.apvts, "waveCharacter", charKnob));

    setupKnob (waveMixKnob);
    setupLabel (waveMixLbl, "WAVE MIX");
    waveMixAtt.reset (new juce::AudioProcessorValueTreeState::SliderAttachment (
        p.apvts, "waveMix", waveMixKnob));

    addAndMakeVisible (waveOnBtn);
    waveOnBtn.setButtonText ("WAVEGUIDE  ON");
    waveOnBtn.setClickingTogglesState (true);
    waveOnBtn.setColour (
        juce::TextButton::buttonColourId, gothicLF.graphite);
    waveOnBtn.setColour (
        juce::TextButton::buttonOnColourId, gothicLF.neonRed);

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
    titleLbl.setJustificationType (juce::Justification::centred);
    titleLbl.setColour (
        juce::Label::textColourId, gothicLF.neonRed);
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

    // Detach APVTS listeners before destroying their controls.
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
// Main Chassis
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

    auto drawPanel = [this, &g] (
        juce::Rectangle<int> bounds,
        const juce::String& heading)
    {
        auto plate = bounds.toFloat();

        juce::ColourGradient gradient (
            juce::Colour (0xff292929),
            plate.getX(), plate.getY(),
            juce::Colour (0xff101010),
            plate.getX(), plate.getBottom(),
            false);

        g.setGradientFill (gradient);
        g.fillRoundedRectangle (plate, 10.0f);

        g.setColour (gothicLF.bloodRed.withAlpha (0.85f));
        g.drawRoundedRectangle (plate, 10.0f, 1.6f);

        g.setColour (juce::Colours::white.withAlpha (0.045f));
        g.drawRoundedRectangle (plate.reduced (3.0f), 8.0f, 1.0f);

        auto headingArea = bounds.reduced (12, 0).removeFromTop (34);

        g.setColour (gothicLF.neonRed);
        g.setFont (juce::Font ("Georgia", 16.0f, juce::Font::bold));

        g.drawFittedText (
            heading,
            headingArea,
            juce::Justification::centred,
            1);

        g.setColour (gothicLF.bloodRed.withAlpha (0.8f));
        g.drawHorizontalLine (
            headingArea.getBottom() + 2,
            static_cast<float> (bounds.getX() + 14),
            static_cast<float> (bounds.getRight() - 14));
    };

    drawPanel (distortionArea, "I  /  DISTORTION");
    drawPanel (waveguideArea, "II  /  WAVEGUIDE");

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
    drawScrew (static_cast<float> (getWidth() - 10), 10.0f);
    drawScrew (10.0f, static_cast<float> (getHeight() - 10));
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

    bounds.removeFromTop (8);

    displayArea = bounds.removeFromTop (220);
    centralDisplay.setBounds (displayArea);

    bounds.removeFromTop (14);

    const int gap = 14;
    const int panelWidth = (bounds.getWidth() - gap) / 2;

    distortionArea = bounds.removeFromLeft (panelWidth);
    bounds.removeFromLeft (gap);
    waveguideArea = bounds;

    auto layoutControls = [] (
        juce::Rectangle<int> panel,
        int controlCount,
        juce::Slider** sliders,
        juce::Label** labels,
        juce::TextButton& button)
    {
        auto content = panel.reduced (9, 42);

        auto buttonArea = content.removeFromBottom (34);
        button.setBounds (buttonArea.reduced (7, 2));

        content.removeFromBottom (7);

        const int columnWidth =
            content.getWidth() / controlCount;

        auto labelRow = content.removeFromTop (24);
        auto knobRow = content;

        for (int i = 0; i < controlCount; ++i)
        {
            const int x = content.getX() + i * columnWidth;

            auto cell = juce::Rectangle<int> (
                x,
                content.getY(),
                columnWidth,
                content.getHeight());

            auto labelCell = juce::Rectangle<int> (
                labelRow.getX() + i * columnWidth,
                labelRow.getY(),
                columnWidth,
                labelRow.getHeight());

            labels[i]->setBounds (labelCell.reduced (1, 0));

            const int knobWidth = juce::jmin (
                76, juce::jmax (48, columnWidth - 4));

            const int knobHeight = juce::jmin (
                112, knobRow.getHeight());

            sliders[i]->setBounds (
                cell.getCentreX() - knobWidth / 2,
                knobRow.getY() + 2,
                knobWidth,
                knobHeight);
        }
    };

    juce::Slider* distortionSliders[] =
    {
        &driveKnob, &toneKnob, &biasKnob, &bodyKnob, &mixKnob
    };

    juce::Label* distortionLabels[] =
    {
        &driveLbl, &toneLbl, &biasLbl, &bodyLbl, &mixLbl
    };

    layoutControls (
        distortionArea, 5,
        distortionSliders, distortionLabels,
        distOnBtn);

    juce::Slider* waveguideSliders[] =
    {
        &rateKnob, &resKnob, &fbKnob,
        &dampKnob, &charKnob, &waveMixKnob
    };

    juce::Label* waveguideLabels[] =
    {
        &rateLbl, &resLbl, &fbLbl,
        &dampLbl, &charLbl, &waveMixLbl
    };

    layoutControls (
        waveguideArea, 6,
        waveguideSliders, waveguideLabels,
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
