#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

#include "PluginProcessor.h"

class WaveringAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit WaveringAudioProcessorEditor (WaveringAudioProcessor&);
    ~WaveringAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:

    //==============================================================
    // GOTHIC LOOK AND FEEL
    //==============================================================

    class GothicLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        GothicLookAndFeel();

        void drawRotarySlider (
            juce::Graphics&,
            int x,
            int y,
            int width,
            int height,
            float sliderPos,
            const float rotaryStartAngle,
            const float rotaryEndAngle,
            juce::Slider&) override;

        juce::Font getLabelFont (juce::Label&) override;

        void drawLabel (
            juce::Graphics&,
            juce::Label&) override;

        const juce::Colour bgBlack       { 0xff050505 };
        const juce::Colour graphite      { 0xff171717 };
        const juce::Colour steel         { 0xff343434 };
        const juce::Colour neonRed       { 0xffff1744 };
        const juce::Colour bloodRed      { 0xff850018 };
        const juce::Colour textSilver    { 0xffd0c8c8 };
        const juce::Colour darkBurgundy  { 0xff240609 };
        const juce::Colour woodBrown     { 0xff382116 };
    };

    GothicLookAndFeel gothicLF;

    //==============================================================
    // CENTRAL DISPLAY
    //==============================================================

    class CentralDisplay : public juce::Component
    {
    public:
        explicit CentralDisplay (WaveringAudioProcessor&);

        void paint (juce::Graphics&) override;
        void resized() override;

        void nextPage();
        void previousPage();

    private:

        enum class Page
        {
            VuMeter = 0,
            Scope,
            Spectrum,
            Distortion,
            Waveguide,
            Count = 3
        };

        WaveringAudioProcessor& processor;

        int currentPage = 0;

        juce::TextButton previousButton;
        juce::TextButton nextButton;

        // Analog meter ballistics.
        float inputMeterLevel = 0.0f;

        juce::String getPageName() const;

        void saveCurrentPage();

        void drawVuMeterPage (
            juce::Graphics&,
            juce::Rectangle<float>);

        void drawScopePage (
            juce::Graphics&,
            juce::Rectangle<float>);

        void drawSpectrumPage (
            juce::Graphics&,
            juce::Rectangle<float>);

        void drawDistortionPage (
            juce::Graphics&,
            juce::Rectangle<float>);

        void drawWaveguidePage (
            juce::Graphics&,
            juce::Rectangle<float>);

        void drawWaveform (
            juce::Graphics&,
            juce::Rectangle<float>,
            const WaveringAudioProcessor::VisualizationData&,
            bool showInput,
            bool showOutput);

        void drawAnalogMeter (
            juce::Graphics&,
            juce::Rectangle<float>,
            const juce::String&,
            float level);

        float getParameterValue (
            const juce::String& parameterID) const noexcept;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CentralDisplay)
    };

    CentralDisplay centralDisplay;

    //==============================================================
    // PREMIUM ROTARY KNOBS
    //==============================================================

    struct PremiumKnob : public juce::Slider
    {
        PremiumKnob()
        {
            setSliderStyle (
                juce::Slider::RotaryHorizontalVerticalDrag);

            setTextBoxStyle (
                juce::Slider::TextBoxBelow,
                false,
                60,
                20);
        }
    };

    struct GothicLabel : public juce::Label
    {
        GothicLabel()
        {
            setJustificationType (
                juce::Justification::centred);

            setFont (
                juce::Font (
                    "Georgia",
                    12.0f,
                    juce::Font::bold));
        }
    };

    //==============================================================
    // APVTS ATTACHMENTS
    //==============================================================

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::SliderAttachment>
        driveAtt,
        toneAtt,
        biasAtt,
        bodyAtt,
        mixAtt,
        rateAtt,
        resAtt,
        fbAtt,
        dampAtt,
        charAtt,
        waveMixAtt;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::ButtonAttachment>
        distOnAtt,
        waveOnAtt;

    //==============================================================
    // DISTORTION CONTROLS
    //==============================================================

    PremiumKnob driveKnob;
    PremiumKnob toneKnob;
    PremiumKnob biasKnob;
    PremiumKnob bodyKnob;
    PremiumKnob mixKnob;

    GothicLabel driveLbl;
    GothicLabel toneLbl;
    GothicLabel biasLbl;
    GothicLabel bodyLbl;
    GothicLabel mixLbl;

    juce::TextButton distOnBtn;

    //==============================================================
    // WAVEGUIDE CONTROLS
    //==============================================================

    PremiumKnob rateKnob;
    PremiumKnob resKnob;
    PremiumKnob fbKnob;
    PremiumKnob dampKnob;
    PremiumKnob charKnob;
    PremiumKnob waveMixKnob;

    GothicLabel rateLbl;
    GothicLabel resLbl;
    GothicLabel fbLbl;
    GothicLabel dampLbl;
    GothicLabel charLbl;
    GothicLabel waveMixLbl;

    juce::TextButton waveOnBtn;

    //==============================================================
    // UNIFIED CHASSIS
    //==============================================================

    GothicLabel titleLbl;

    juce::Rectangle<int> displayArea;
    juce::Rectangle<int> controlArea;
    juce::Rectangle<int> distortionArea;
    juce::Rectangle<int> waveguideArea;

    // Visual-only speaker response.
    // These values never enter DSP processing.
    juce::Rectangle<int> speakerLeftArea;
    juce::Rectangle<int> speakerRightArea;

    float speakerLevel = 0.0f;
    float speakerPhase = 0.0f;
    float speakerDisplacement = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (
        WaveringAudioProcessorEditor)
};