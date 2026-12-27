#pragma once

#include <optional>
#include <vector>

/** Finds the pitch of one window of audio with YIN (de Cheveigne and Kawahara, 2002).

    Meant for audio that has been low-passed and brought down to about 24 kHz: the cost grows
    with the square of the sample rate.
*/
class PitchDetector
{
public:
    static constexpr double kMinFrequency = 35.0;
    static constexpr double kMaxFrequency = 1500.0;

    explicit PitchDetector (double sampleRate);

    /** How many samples detect() reads. */
    int getWindowSize() const noexcept      { return integrationLength + maxLag; }

    /** Returns the frequency in Hz, or nothing if the window has no clear pitch in range. */
    std::optional<double> detect (const float* window) noexcept;

private:
    void computeDifference (const float* window) noexcept;
    int findPeriod() const noexcept;
    double interpolate (int lag) const noexcept;

    double sampleRate;
    int maxLag, integrationLength;
    std::vector<float> difference, normalised; // Both indexed by lag.
};
