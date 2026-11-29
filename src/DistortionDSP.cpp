
#include "DistortionDSP.h"

namespace
{
constexpr float pi = 3.14159265358979323846f;

constexpr float maximumWet = 1.0f;
constexpr float maximumInput = 16.0f;

constexpr float minimumSampleRate = 8000.0f;
constexpr float maximumSampleRate = 384000.0f;

constexpr double smoothingTimeSeconds = 0.015;
}

void DistortionDSP::Smoother::reset(
    int rampSamples,
    float initial) noexcept
{
    rampLength = std::max(1, rampSamples);
    current = initial;
    target = initial;
    increment = 0.0f;
    remaining = 0;
}

void DistortionDSP::Smoother::setTarget(float value) noexcept
{
    if (!std::isfinite(value) || value == target)
        return;

    target = value;
    remaining = rampLength;

    increment = (target - current)
              / static_cast<float>(remaining);
}

float DistortionDSP::Smoother::next() noexcept
{
    if (remaining > 0)
    {
        current += increment;
        --remaining;

        if (remaining == 0)
            current = target;
    }

    return current;
}

float DistortionDSP::finiteOrZero(float value) noexcept
{
    return std::isfinite(value) ? value : 0.0f;
}

float DistortionDSP::clampParameter(
    float value,
    float low,
    float high) noexcept
{
    return std::clamp(finiteOrZero(value), low, high);
}

int DistortionDSP::validModeIndex(Mode mode) noexcept
{
    const int value = static_cast<int>(mode);
    return value >= 0 && value <= 4 ? value : 0;
}

int DistortionDSP::validCircuitIndex(Circuit circuit) noexcept
{
    const int value = static_cast<int>(circuit);
    return value >= 0 && value <= 2 ? value : 0;
}

void DistortionDSP::prepare(
    double newSampleRate,
    const Parameters& initial) noexcept
{
    if (!std::isfinite(newSampleRate)
        || newSampleRate < minimumSampleRate)
    {
        sampleRate = 44100.0;
    }
    else
    {
        sampleRate = std::clamp(
            newSampleRate,
            static_cast<double>(minimumSampleRate),
            static_cast<double>(maximumSampleRate));
    }

    const int rampSamples = std::max(
        1,
        static_cast<int>(sampleRate * smoothingTimeSeconds));

    driveSmoother.reset(
        rampSamples,
        clampParameter(initial.drive, 0.0f, 10.0f));

    biasSmoother.reset(
        rampSamples,
        clampParameter(initial.bias, 0.0f, 10.0f));

    bodySmoother.reset(
        rampSamples,
        clampParameter(initial.body, 0.0f, 10.0f));

    sustainSmoother.reset(
        rampSamples,
        clampParameter(initial.sustain, 0.0f, 10.0f));

    outputSmoother.reset(
        rampSamples,
        clampParameter(initial.output, 0.0f, 10.0f));

    mixSmoother.reset(
        rampSamples,
        clampParameter(initial.mix, 0.0f, 10.0f));

    enableSmoother.reset(
        rampSamples,
        initial.enabled ? 1.0f : 0.0f);

    const float normalizedTone =
        clampParameter(initial.tone, 0.0f, 10.0f) * 0.1f;

    const float cutoff =
        500.0f * std::pow(36.0f, normalizedTone);

    const float safeCutoff = std::min(
        cutoff,
        static_cast<float>(sampleRate * 0.45));

    const float coefficient = 1.0f - std::exp(
        -2.0f * pi * safeCutoff / static_cast<float>(sampleRate));

    toneCoefficientSmoother.reset(
        rampSamples,
        std::clamp(coefficient, 0.0f, 1.0f));

    currentMode =
        static_cast<Mode>(validModeIndex(initial.mode));

    previousMode = currentMode;

    currentCircuit =
        static_cast<Circuit>(validCircuitIndex(initial.circuit));

    previousCircuit = currentCircuit;

    transitionLength = rampSamples;
    transitionRemaining = 0;

    reset();
}

void DistortionDSP::reset() noexcept
{
    toneStateLeft = 0.0f;
    toneStateRight = 0.0f;
}

void DistortionDSP::setParameters(
    const Parameters& parameters) noexcept
{
    driveSmoother.setTarget(
        clampParameter(parameters.drive, 0.0f, 10.0f));

    biasSmoother.setTarget(
        clampParameter(parameters.bias, 0.0f, 10.0f));

    bodySmoother.setTarget(
        clampParameter(parameters.body, 0.0f, 10.0f));

    sustainSmoother.setTarget(
        clampParameter(parameters.sustain, 0.0f, 10.0f));

    outputSmoother.setTarget(
        clampParameter(parameters.output, 0.0f, 10.0f));

    mixSmoother.setTarget(
        clampParameter(parameters.mix, 0.0f, 10.0f));

    enableSmoother.setTarget(
        parameters.enabled ? 1.0f : 0.0f);

    // Calculate the filter coefficient outside the per-sample loop.
    const float normalizedTone =
        clampParameter(parameters.tone, 0.0f, 10.0f) * 0.1f;

    const float cutoff =
        500.0f * std::pow(36.0f, normalizedTone);

    const float safeCutoff = std::min(
        cutoff,
        static_cast<float>(sampleRate * 0.45));

    const float coefficient = 1.0f - std::exp(
        -2.0f * pi * safeCutoff / static_cast<float>(sampleRate));

    toneCoefficientSmoother.setTarget(
        std::clamp(coefficient, 0.0f, 1.0f));

    const Mode requestedMode =
        static_cast<Mode>(validModeIndex(parameters.mode));

    const Circuit requestedCircuit =
        static_cast<Circuit>(validCircuitIndex(parameters.circuit));

    if (requestedMode != currentMode
        || requestedCircuit != currentCircuit)
    {
        previousMode = currentMode;
        previousCircuit = currentCircuit;

        currentMode = requestedMode;
        currentCircuit = requestedCircuit;

        transitionRemaining = transitionLength;
    }
}

float DistortionDSP::processWaveshaper(
    float input,
    Mode mode) noexcept
{
    switch (mode)
    {
        case Mode::drive:
            return std::tanh(input);

        case Mode::overdrive:
        {
            const float asymmetric =
                input >= 0.0f ? input * 1.08f : input * 0.92f;

            return std::tanh(asymmetric * 1.45f)
                 / std::tanh(1.45f);
        }

        case Mode::distortion:
            return (2.0f / pi) * std::atan(input * 3.2f);

        case Mode::fuzz:
        {
            const float boosted = input * 4.5f;
            const float shaped = std::tanh(boosted);

            const float folded = std::sin(
                std::clamp(boosted, -pi * 0.5f, pi * 0.5f));

            return std::clamp(
                0.78f * shaped + 0.22f * folded,
                -1.0f,
                1.0f);
        }

        case Mode::hardClip:
            return std::clamp(input * 2.2f, -1.0f, 1.0f);
    }

    return std::tanh(input);
}

float DistortionDSP::processCircuit(
    float input,
    Circuit circuit,
    float bias) noexcept
{
    const float biasOffset = (bias - 5.0f) * 0.025f;

    switch (circuit)
    {
        case Circuit::tube:
        {
            const float biased = input + biasOffset;
            const float positive = std::tanh(biased * 1.15f);
            const float negative = std::tanh(biased * 0.92f);

            return biased >= 0.0f ? positive : negative;
        }

        case Circuit::digital:
            return std::clamp(input * 1.35f, -1.0f, 1.0f);

        case Circuit::hybrid:
        {
            const float tube =
                std::tanh(input * 1.1f + biasOffset);

            const float digital =
                std::clamp(input * 1.5f, -1.0f, 1.0f);

            return 0.5f * tube + 0.5f * digital;
        }
    }

    return input;
}

float DistortionDSP::processChannel(
    float input,
    float& toneState,
    float toneCoefficient,
    float drive,
    float bias,
    float body,
    float sustain,
    float output,
    Mode mode,
    Circuit circuit) noexcept
{
    const float boundedInput = std::clamp(
        finiteOrZero(input),
        -maximumInput,
        maximumInput);

    const float driveGain = 1.0f + drive * 2.0f;
    const float sustainGain = 1.0f + sustain * 0.35f;

    const float biasOffset = (bias - 5.0f) * 0.08f;

    const float driven = finiteOrZero(
        boundedInput * driveGain * sustainGain + biasOffset);

    const float shaped = processWaveshaper(driven, mode);
    const float circuitOutput =
        processCircuit(shaped, circuit, bias);

    const float coefficient = std::clamp(
        finiteOrZero(toneCoefficient),
        0.0f,
        1.0f);

    toneState += coefficient * (circuitOutput - toneState);
    toneState = finiteOrZero(toneState);

    const float bodyGain =
        1.0f + (body - 5.0f) * 0.025f;

    // Output value 5 is unity gain.
    const float outputGain = 0.25f + output * 0.15f;

    return finiteOrZero(
        toneState * bodyGain * outputGain);
}

void DistortionDSP::processFrame(
    float inputLeft,
    float inputRight,
    bool stereo,
    float& outputLeft,
    float& outputRight) noexcept
{
    const float drive = driveSmoother.next();
    const float toneCoefficient = toneCoefficientSmoother.next();
    const float bias = biasSmoother.next();
    const float body = bodySmoother.next();
    const float sustain = sustainSmoother.next();
    const float output = outputSmoother.next();

    const float mix = mixSmoother.next() * 0.1f;
    const float enabled = enableSmoother.next();

    const float dryLeft = finiteOrZero(inputLeft);
    const float dryRight =
        stereo ? finiteOrZero(inputRight) : dryLeft;

    // Exact dry bypass. The effect's filter state is left untouched.
    if (mix <= 0.0f || enabled <= 0.0f)
    {
        outputLeft = dryLeft;
        outputRight = stereo ? dryRight : 0.0f;
        return;
    }

    const float transition = transitionRemaining > 0
        ? 1.0f
            - static_cast<float>(transitionRemaining)
                / static_cast<float>(transitionLength)
        : 1.0f;

    auto render = [&](float input,
                      float& toneState,
                      Mode renderMode,
                      Circuit renderCircuit) noexcept
    {
        return std::clamp(
            processChannel(
                input,
                toneState,
                toneCoefficient,
                drive,
                bias,
                body,
                sustain,
                output,
                renderMode,
                renderCircuit),
            -maximumWet,
            maximumWet);
    };

    float wetLeft = 0.0f;
    float wetRight = 0.0f;

    if (transitionRemaining > 0)
    {
        // Keep independent filter-state copies for both algorithms.
        // This prevents processing the same state twice in one sample.
        float oldToneLeft = toneStateLeft;
        float newToneLeft = toneStateLeft;

        const float oldLeft = render(
            dryLeft,
            oldToneLeft,
            previousMode,
            previousCircuit);

        const float newLeft = render(
            dryLeft,
            newToneLeft,
            currentMode,
            currentCircuit);

        wetLeft = oldLeft + (newLeft - oldLeft) * transition;

        // Blend the filter states as well, so the next sample starts
        // from a continuous state rather than from one abrupt branch.
        toneStateLeft =
            oldToneLeft + (newToneLeft - oldToneLeft) * transition;

        if (stereo)
        {
            float oldToneRight = toneStateRight;
            float newToneRight = toneStateRight;

            const float oldRight = render(
                dryRight,
                oldToneRight,
                previousMode,
                previousCircuit);

            const float newRight = render(
                dryRight,
                newToneRight,
                currentMode,
                currentCircuit);

            wetRight =
                oldRight + (newRight - oldRight) * transition;

            toneStateRight =
                oldToneRight
                + (newToneRight - oldToneRight) * transition;
        }
        else
        {
            wetRight = wetLeft;
        }

        --transitionRemaining;
    }
    else
    {
        wetLeft = render(
            dryLeft,
            toneStateLeft,
            currentMode,
            currentCircuit);

        wetRight = stereo
            ? render(
                dryRight,
                toneStateRight,
                currentMode,
                currentCircuit)
            : wetLeft;
    }

    const float wetMix =
        std::clamp(mix * enabled, 0.0f, 1.0f);

    outputLeft = finiteOrZero(
        dryLeft + (wetLeft - dryLeft) * wetMix);

    outputRight = stereo
        ? finiteOrZero(
            dryRight + (wetRight - dryRight) * wetMix)
        : 0.0f;
}
