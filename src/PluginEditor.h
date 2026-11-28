
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class WaveringAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    WaveringAudioProcessorEditor (WaveringAudioProcessor&);
    ~WaveringAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    //======================================================================
    // Premium Gothic Look And Feel
    //======================================================================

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
        void drawLabel (juce::Graphics&, juce::Label&) override;

        const juce::Colour bgBlack { 0xff050505 };
        const juce::Colour graphite { 0xff1a1a1a };
        const juce::Colour steel { 0xff2a2a2a };
        const juce::Colour neonRed { 0xffff0033 };
        const juce::Colour bloodRed { 0xff8a0000 };
        const juce::Colour textSilver { 0xffcccccc };
        const juce::Colour darkBurgundy { 0xff240609 };
        const juce::Colour woodBrown { 0xff382116 };
    };

    GothicLookAndFeel gothicLF;

    //======================================================================
    // Central Display
    //======================================================================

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
            Main = 0,
            Scope,
            Spectrum,
            Distortion,
            Waveguide,
            System,
            VuMeter,
            Count
        };

        WaveringAudioProcessor& processor;

        int currentPage = 0;

        juce::TextButton previousButton;
        juce::TextButton nextButton;

        juce::String getPageName() const;

        void drawMainPage (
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

        void drawSystemPage (
            juce::Graphics&,
            juce::Rectangle<float>);

        void drawVuMeterPage (
            juce::Graphics&,
            juce::Rectangle<float>);

        void drawWaveform (
            juce::Graphics&,
            juce::Rectangle<float>,
            const WaveringAudioProcessor::VisualizationData&,
            bool showInput,
            bool showOutput);

        float getParameterValue (
            const juce::String& parameterID) const noexcept;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CentralDisplay)
    };

    CentralDisplay centralDisplay;

    //======================================================================
    // Premium Knobs
    //======================================================================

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

    //======================================================================
    // APVTS Attachments
    //======================================================================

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

    //======================================================================
    // Distortion Controls
    //======================================================================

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

    //======================================================================
    // Waveguide Controls
    //======================================================================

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

    //======================================================================
    // Main Interface
    //======================================================================

    GothicLabel titleLbl;

    juce::Rectangle<int> displayArea;
    juce::Rectangle<int> distortionArea;
    juce::Rectangle<int> waveguideArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (
        WaveringAudioProcessorEditor)
};
