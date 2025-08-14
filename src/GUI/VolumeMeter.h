#pragma once

#include <string>

namespace SoundServer
{
class VolumeMeter
{
public:
    VolumeMeter(const std::string& name);
    ~VolumeMeter() = default;

    void Render(float level);

private:
    std::string m_Name;
    float m_PeakLevel = 0.0f;
    float m_PeakHoldTime = 0.0f;

    static constexpr float PEAK_HOLD_DURATION = 1.0f;  // in seconds
    static constexpr float PEAK_DECAY_RATE = 2.0f;
};
}  // namespace SoundServer