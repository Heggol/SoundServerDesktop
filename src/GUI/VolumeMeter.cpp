#include "VolumeMeter.h"

#include <imgui.h>

#include <algorithm>
#include <cmath>

namespace SoundServer
{
VolumeMeter::VolumeMeter(const std::string& name) : m_Name(name) {}

void VolumeMeter::Render(float level)
{
    ImGui::BeginGroup();

    float levelDb = level > 0.0f ? 20.0f * std::log10f(level) : -60.0f;
    levelDb = std::max(levelDb, -60.0f);

    // Normalize to 0-1 range (-60dB to 0dB)
    float normalizedLevel = (levelDb + 60.0f) / 60.0f;

    if(normalizedLevel > m_PeakLevel)
    {
        m_PeakLevel = normalizedLevel;
        m_PeakHoldTime = PEAK_HOLD_DURATION;
    }
    else if(m_PeakHoldTime > 0.0f)
    {
        m_PeakHoldTime -= ImGui::GetIO().DeltaTime;
    }
    else
    {
        m_PeakLevel -= PEAK_DECAY_RATE * ImGui::GetIO().DeltaTime;
        m_PeakLevel = std::max(m_PeakLevel, 0.0f);
    }

    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();
    ImVec2 canvas_size = ImVec2(200, 30);
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    draw_list->AddRectFilled(canvas_pos,
                             ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y),
                             IM_COL32(20, 20, 20, 255));

    float barWidth = canvas_size.x * normalizedLevel;
    if(barWidth > 0)
    {
        ImU32 color;
        if(normalizedLevel < 0.7f)
        {
            float t = normalizedLevel / 0.7f;
            color = ImGui::ColorConvertFloat4ToU32(ImVec4(t, 1.0f, 0.0f, 1.0f));
        }
        else
        {
            float t = (normalizedLevel - 0.7f) / 0.3f;
            color = ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 1.0f - t, 0.0f, 1.0f));
        }

        draw_list->AddRectFilled(
            canvas_pos, ImVec2(canvas_pos.x + barWidth, canvas_pos.y + canvas_size.y), color);
    }

    if(m_PeakLevel > 0.0f)
    {
        float peakX = canvas_pos.x + canvas_size.x * m_PeakLevel;
        draw_list->AddLine(ImVec2(peakX, canvas_pos.y),
                           ImVec2(peakX, canvas_pos.y + canvas_size.y),
                           IM_COL32(255, 255, 255, 255),
                           2.0f);
    }

    draw_list->AddRect(canvas_pos,
                       ImVec2(canvas_pos.x + canvas_size.x, canvas_pos.y + canvas_size.y),
                       IM_COL32(100, 100, 100, 255));

    ImGui::SetCursorScreenPos(ImVec2(canvas_pos.x, canvas_pos.y + canvas_size.y + 5));
    ImGui::Dummy(ImVec2(0, 0));
    ImGui::Text("%s: %.1f dB", m_Name.c_str(), levelDb);

    ImGui::SetCursorScreenPos(ImVec2(canvas_pos.x, canvas_pos.y + canvas_size.y + 20));
    ImGui::Dummy(ImVec2(0, 0));

    ImGui::EndGroup();
}
}  // namespace SoundServer