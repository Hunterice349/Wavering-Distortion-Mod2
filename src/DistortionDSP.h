
#pragma once

#include <algorithm>
#include <cmath>

class DistortionDSP
{
public:
    // Numeric order is preserved for compatibility with saved projects.
    enum class Mode : int
    {
        drive = 0,
        overdrive,
        distortion,
        fuzz,
        hardClip
    };

    enum class Circuit : int
    {
        tube = 0,
        digital,
        hybrid
    };

    struct Parameters
    {
        float drive = 0.0f;
        float tone = 5.0f;
        float bias = 5.0f;
        float body = 5.0f;
        float sustain = 0.0f;
        float output = 5.0f;
        float mix = 10.0f;

        Mode mode = Mode::drive;
        Circuit circuit = Circuit::tube;
        bool enabled = true;
    };

    void prepare(double sampleRate,
                 const Parameters& initial) noexcept;

    void reset() noexcept;

    void setParameters(const Parameters& parameters) noexcept;

    void processFrame(float inputLeft,
                      float inputRight,
                      bool stereo,
                      float& outputLeft,
                      float& outputRight) noexcept;

private:
    class Smoother
    {
    public:
        void reset(int rampSamples, float initial) noexcept;
        void setTarget(float value) noexcept;
        float next() noexcept;

    private:
        float current = 0.0f;
        float target = 0.0f;
        float increment = 0.0f;
        int remaining = 0;
        int rampLength = 1;
    };

    static float finiteOrZero(float value) noexcept;

    static float clampParameter(float value,
                                float low,
                                float high) noexcept;

    static int validModeIndex(Mode mode) noexcept;
    static int validCircuitIndex(Circuit circuit) noexcept;

    static float processWaveshaper(float input,
                                   Mode mode) noexcept;

    static float processCircuit(float input,
                                Circuit circuit,
                                float bias) noexcept;

    float processChannel(float input,
                         float& toneState,
                         float toneCoefficient,
                         float drive,
                         float bias,
                         float body,
                         float sustain,
                         float output,
                         Mode mode,
                         Circuit circuit) noexcept;

    double sampleRate = 44100.0;

    float toneStateLeft = 0.0f;
    float toneStateRight = 0.0f;

    Smoother driveSmoother;
    Smoother toneCoefficientSmoother;
    Smoother biasSmoother;
    Smoother bodySmoother;
    Smoother sustainSmoother;
    Smoother outputSmoother;
    Smoother mixSmoother;
    Smoother enableSmoother;

    Mode currentMode = Mode::drive;
    Mode previousMode = Mode::drive;

    Circuit currentCircuit = Circuit::tube;
    Circuit previousCircuit = Circuit::tube;

    int transitionRemaining = 0;
    int transitionLength = 1;
};
