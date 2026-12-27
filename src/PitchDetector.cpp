#include "PitchDetector.h"

#include <array>
#include <cmath>

namespace
{

/** A window counts as pitched if this little of its energy fails to repeat. */
constexpr float kMaxAperiodicity = 0.15f;

/** Multiples of the period repeat as well as the period itself. The shortest lag within
    this distance of the best one is taken, which avoids answers an octave too low. A larger
    value would give answers an octave too high for notes with a weak fundamental. */
constexpr float kOctaveTolerance = 0.04f;

/** Half a semitone, so that notes at the very ends of the range can be out of tune. */
constexpr double kRangeMargin = 1.03;

constexpr int kNumLanes = 8;

} // namespace

PitchDetector::PitchDetector (double rate)
    : sampleRate (rate),
      maxLag ((int) std::ceil (rate * kRangeMargin / kMinFrequency) + 2),
      // A little more than one period of the lowest note.
      integrationLength (((int) (rate * 0.036) / kNumLanes + 1) * kNumLanes),
      difference ((size_t) maxLag + 1),
      normalised ((size_t) maxLag + 1)
{
}

std::optional<double> PitchDetector::detect (const float* window) noexcept
{
    computeDifference (window);

    const auto lag = findPeriod();

    if (lag == 0)
        return {};

    const auto frequency = sampleRate / interpolate (lag);

    // The search also covers shorter periods than allowed. Without that, a note above the
    // range would be reported one or more octaves too low.
    if (frequency < kMinFrequency / kRangeMargin || frequency > kMaxFrequency * kRangeMargin)
        return {};

    return frequency;
}

void PitchDetector::computeDifference (const float* window) noexcept
{
    difference[0] = 0.0f;
    normalised[0] = 1.0f;
    auto runningSum = 0.0;

    for (int lag = 1; lag <= maxLag; ++lag)
    {
        const auto* delayed = window + lag;

        // Separate sums let the compiler vectorise this without relaxing its float rules.
        std::array<float, kNumLanes> lanes {};

        for (int i = 0; i < integrationLength; i += kNumLanes)
        {
            for (int lane = 0; lane < kNumLanes; ++lane)
            {
                const auto delta = window[i + lane] - delayed[i + lane];
                lanes[(size_t) lane] += delta * delta;
            }
        }

        auto sum = 0.0f;

        for (const auto lane : lanes)
            sum += lane;

        runningSum += sum;
        difference[(size_t) lag] = sum;
        normalised[(size_t) lag] = runningSum > 0.0 ? (float) (sum * lag / runningSum) : 1.0f;
    }
}

int PitchDetector::findPeriod() const noexcept
{
    const auto isDip = [this] (size_t lag)
    {
        return normalised[lag] < normalised[lag - 1] && normalised[lag] <= normalised[lag + 1];
    };

    auto best = kMaxAperiodicity;

    for (size_t lag = 2; lag < (size_t) maxLag; ++lag)
        if (isDip (lag) && normalised[lag] < best)
            best = normalised[lag];

    if (best >= kMaxAperiodicity)
        return 0;

    for (size_t lag = 2; lag < (size_t) maxLag; ++lag)
        if (isDip (lag) && normalised[lag] <= best + kOctaveTolerance)
            return (int) lag;

    return 0;
}

double PitchDetector::interpolate (int lag) const noexcept
{
    // Normalising moves the dips slightly, so the exact position comes from the plain
    // difference, whose nearest dip can be one lag away.
    while (lag + 1 < maxLag && difference[(size_t) lag + 1] < difference[(size_t) lag])
        ++lag;

    while (lag > 2 && difference[(size_t) lag - 1] < difference[(size_t) lag])
        --lag;

    const double before = difference[(size_t) lag - 1];
    const double at = difference[(size_t) lag];
    const double after = difference[(size_t) lag + 1];
    const auto curvature = before - 2.0 * at + after;

    return curvature > 0.0 ? lag + 0.5 * (before - after) / curvature : (double) lag;
}
