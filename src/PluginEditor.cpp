#include "DistortionDSP.h"

namespace
{
constexpr float pi = 3.14159265358979323846f;

constexpr float maximumWet = 1.0f;
constexpr float maximumInput = 16.0f;

constexpr float minimumSampleRate = 8000.0f;
constexpr float maximumSampleRate = 384000.0f;

constexpr double smoothingTimeSeconds = 0.015;

constexpr float bodyCutoffHz = 180.0f;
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

int DistortionDSP::validCharacterIndex(Character character) noexcept
{
    const int value = static_cast<int>(character);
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

    toneSmoother.reset(
        rampSamples,
        clampParameter(initial.tone, 0.0f, 10.0f));

    biasSmoother.reset(
        rampSamples,
        clampParameter(initial.bias, 0.0f, 10.0f));

    bodySmoother.reset(
        rampSamples,
        clampParameter(initial.body, 0.0f, 10.0f));

    mixSmoother.reset(
        rampSamples,
        clampParameter(initial.mix, 0.0f, 10.0f));

    modeSmoother.reset(
        rampSamples,
        static_cast<float>(validModeIndex(initial.mode)));

    characterSmoother.reset(
        rampSamples,
        static_cast<float>(validCharacterIndex(initial.character)));

    enableSmoother.reset(
        rampSamples,
        initial.enabled ? 1.0f : 0.0f);

    reset();
}

void DistortionDSP::reset() noexcept
{
    toneStateLeft = 0.0f;
    toneStateRight = 0.0f;

    bodyStateLeft = 0.0f;
    bodyStateRight = 0.0f;
}

void DistortionDSP::setParameters(
    const Parameters& parameters) noexcept
{
    driveSmoother.setTarget(
        clampParameter(parameters.drive, 0.0f, 10.0f));

    toneSmoother.setTarget(
        clampParameter(parameters.tone, 0.0f, 10.0f));

    biasSmoother.setTarget(
        clampParameter(parameters.bias, 0.0f, 10.0f));

    bodySmoother.setTarget(
        clampParameter(parameters.body, 0.0f, 10.0f));

    mixSmoother.setTarget(
        clampParameter(parameters.mix, 0.0f, 10.0f));

    modeSmoother.setTarget(
        static_cast<float>(validModeIndex(parameters.mode)));

    characterSmoother.setTarget(
        static_cast<float>(validCharacterIndex(parameters.character)));

    enableSmoother.setTarget(
        parameters.enabled ? 1.0f : 0.0f);
}

float DistortionDSP::processWaveshaper(
    float input,
    Mode mode,
    Character character) noexcept
{
    const float safeInput = finiteOrZero(input);

    float shaped = 0.0f;

    // First stage: select the distortion algorithm.
    // Drive + Tube intentionally retains the original tanh curve.
    switch (mode)
    {
        case Mode::drive:
            shaped = std::tanh(safeInput);
            break;

        case Mode::overdrive:
        {
            const float asymmetric =
                safeInput >= 0.0f
                    ? safeInput * 1.08f
                    : safeInput * 0.92f;

            shaped = std::tanh(asymmetric * 1.45f)
                   / std::tanh(1.45f);
            break;
        }

        case Mode::distortion:
            shaped = (2.0f / pi)
                   * std::atan(safeInput * 3.2f);
            break;

        case Mode::fuzz:
        {
            const float boosted = safeInput * 4.5f;
            const float soft = std::tanh(boosted);

            const float folded = std::sin(
                std::clamp(
                    boosted,
                    -pi * 0.5f,
                    pi * 0.5f));

            shaped = std::clamp(
                0.78f * soft + 0.22f * folded,
                -1.0f,
                1.0f);
            break;
        }

        case Mode::hardClip:
            shaped = std::clamp(
                safeInput * 2.2f,
                -1.0f,
                1.0f);
            break;
    }

    shaped = finiteOrZero(shaped);

    // Second stage: select the saturation character.
    // Tube is transparent for the legacy Drive curve.
    switch (character)
    {
        case Character::tube:
        {
            if (mode == Mode::drive)
                return shaped;

            const float tube = std::tanh(shaped * 1.18f)
                             / std::tanh(1.18f);

            return finiteOrZero(tube);
        }

        case Character::digital:
        {
            return finiteOrZero(
                std::clamp(
                    shaped * 1.35f,
                    -1.0f,
                    1.0f));
        }

        case Character::hybrid:
        {
            const float tube = std::tanh(shaped * 1.18f)
                             / std::tanh(1.18f);

            const float digital = std::clamp(
                shaped * 1.35f,
                -1.0f,
                1.0f);

            return finiteOrZero(
                0.5f * tube + 0.5f * digital);
        }
    }

    return finiteOrZero(shaped);
}

float DistortionDSP::processChannel(
    float input,
    float& toneState,
    float& bodyState,
    float tone,
    float drive,
    float bias,
    float body,
    float modePosition,
    float characterPosition) noexcept
{
    const float boundedInput = std::clamp(
        finiteOrZero(input),
        -maximumInput,
        maximumInput);

    // Drive range: 0..10.
    // At Drive = 2, the gain is 5, preserving the legacy test setup.
    const float driveGain = 1.0f + drive * 2.0f;

    // BIAS:
    // 0 = negative asymmetry
    // 5 = neutral
    // 10 = positive asymmetry
    const float biasAmount = (bias - 5.0f) * 0.055f;

    const float biasedInput =
        boundedInput + biasAmount;

    const float positiveGain =
        1.0f + std::max(0.0f, biasAmount) * 0.8f;

    const float negativeGain =
        1.0f + std::max(0.0f, -biasAmount) * 0.8f;

    const float asymmetricInput =
        biasedInput >= 0.0f
            ? biasedInput * positiveGain
            : biasedInput * negativeGain;

    const float driven = finiteOrZero(
        asymmetricInput * driveGain);

    // Clamp selector positions before converting them to indices.
    const float boundedMode = std::clamp(
        finiteOrZero(modePosition),
        0.0f,
        4.0f);

    const float boundedCharacter = std::clamp(
        finiteOrZero(characterPosition),
        0.0f,
        2.0f);

    const int lowerMode =
        static_cast<int>(boundedMode);

    const int upperMode =
        std::min(lowerMode + 1, 4);

    const float modeFraction =
        boundedMode - static_cast<float>(lowerMode);

    const int lowerCharacter =
        static_cast<int>(boundedCharacter);

    const int upperCharacter =
        std::min(lowerCharacter + 1, 2);

    const float characterFraction =
        boundedCharacter - static_cast<float>(lowerCharacter);

    // Evaluate the selected mode and character together.
    // This avoids mixing unrelated processing paths.
    const auto evaluate =
        [driven](int modeIndex, int characterIndex) noexcept
        {
            return DistortionDSP::processWaveshaper(
                driven,
                static_cast<Mode>(modeIndex),
                static_cast<Character>(characterIndex));
        };

    // Interpolate between adjacent distortion modes for Tube.
    const float lowerModeTube =
        evaluate(lowerMode, 0);

    const float upperModeTube =
        evaluate(upperMode, 0);

    const float tubeResult =
        lowerModeTube
        + (upperModeTube - lowerModeTube) * modeFraction;

    // Interpolate between adjacent distortion modes for Digital.
    const float lowerModeDigital =
        evaluate(lowerMode, 1);

    const float upperModeDigital =
        evaluate(upperMode, 1);

    const float digitalResult =
        lowerModeDigital
        + (upperModeDigital - lowerModeDigital) * modeFraction;

    // Interpolate between adjacent distortion modes for Hybrid.
    const float lowerModeHybrid =
        evaluate(lowerMode, 2);

    const float upperModeHybrid =
        evaluate(upperMode, 2);

    const float hybridResult =
        lowerModeHybrid
        + (upperModeHybrid - lowerModeHybrid) * modeFraction;

    // Then interpolate between the character selections.
    float shaped = tubeResult;

    if (lowerCharacter == 0)
    {
        shaped = tubeResult;
    }
    else if (lowerCharacter == 1)
    {
        shaped = digitalResult;
    }
    else
    {
        shaped = hybridResult;
    }

    if (upperCharacter != lowerCharacter)
    {
        const float upperResult =
            upperCharacter == 1
                ? digitalResult
                : hybridResult;

        shaped +=
            (upperResult - shaped) * characterFraction;
    }

    const float wetBeforeTone = finiteOrZero(shaped);

    // TONE: variable low-pass filter.
    // Higher values open the filter and produce a brighter sound.
    const float safeTone =
        std::clamp(tone, 0.0f, 10.0f) * 0.1f;

    const float cutoff =
        500.0f * std::pow(36.0f, safeTone);

    const float safeCutoff = std::min(
        cutoff,
        static_cast<float>(sampleRate * 0.45));

    const float toneCoefficient = 1.0f - std::exp(
        -2.0f * pi * safeCutoff
        / static_cast<float>(sampleRate));

    toneState +=
        toneCoefficient * (wetBeforeTone - toneState);

    toneState = finiteOrZero(toneState);

    // BODY: low-frequency shelf-like enhancement.
    // The centre setting (5) is neutral.
    const float bodyCoefficient = 1.0f - std::exp(
        -2.0f * pi * bodyCutoffHz
        / static_cast<float>(sampleRate));

    bodyState +=
        bodyCoefficient * (toneState - bodyState);

    bodyState = finiteOrZero(bodyState);

    const float bodyAmount =
        (std::clamp(body, 0.0f, 10.0f) - 5.0f) * 0.10f;

    const float bodyProcessed =
        toneState + bodyState * bodyAmount;

    return finiteOrZero(bodyProcessed);
}

void DistortionDSP::processFrame(
    float inputLeft,
    float inputRight,
    bool stereo,
    float& outputLeft,
    float& outputRight) noexcept
{
    const float drive = driveSmoother.next();
    const float tone = toneSmoother.next();
    const float bias = biasSmoother.next();
    const float body = bodySmoother.next();

    const float mix = mixSmoother.next() * 0.1f;

    const float modePosition = modeSmoother.next();
    const float characterPosition = characterSmoother.next();

    const float enabled = enableSmoother.next();

    const float dryLeft = finiteOrZero(inputLeft);

    const float dryRight = stereo
        ? finiteOrZero(inputRight)
        : dryLeft;

    // Exact dry bypass.
    if (mix <= 0.0f || enabled <= 0.0f)
    {
        outputLeft = dryLeft;
        outputRight = stereo ? dryRight : 0.0f;
        return;
    }

    const float wetLeft = std::clamp(
        processChannel(
            dryLeft,
            toneStateLeft,
            bodyStateLeft,
            tone,
            drive,
            bias,
            body,
            modePosition,
            characterPosition),
        -maximumWet,
        maximumWet);

    const float wetRight = stereo
        ? std::clamp(
            processChannel(
                dryRight,
                toneStateRight,
                bodyStateRight,
                tone,
                drive,
                bias,
                body,
                modePosition,
                characterPosition),
            -maximumWet,
            maximumWet)
        : wetLeft;

    const float wetMix = std::clamp(
        mix * enabled,
        0.0f,
        1.0f);

    outputLeft = finiteOrZero(
        dryLeft + (wetLeft - dryLeft) * wetMix);

    outputRight = stereo
        ? finiteOrZero(
            dryRight + (wetRight - dryRight) * wetMix)
        : 0.0f;
}