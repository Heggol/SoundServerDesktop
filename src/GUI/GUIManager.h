#pragma once

#include <GLFW/glfw3.h>

#include <memory>
#include <string>
#include <vector>

#include "../Audio/AudioManager.h"

namespace SoundServer
{
class NetworkManager;
class AudioManager;
class VolumeMeter;

class GUIManager
{
public:
    GUIManager();
    ~GUIManager();

    bool Initialize();
    void Shutdown();
    void Update();
    void Render();
    bool ShouldClose() const;

    void SetNetworkManager(NetworkManager* networkManager)
    {
        m_NetworkManager = networkManager;
    }
    void SetAudioManager(AudioManager* audioManager)
    {
        m_AudioManager = audioManager;
    }

    void UpdateAudioStats(size_t bufferSize, size_t avgBuffer, size_t packetCount)
    {
        m_BufferSize = bufferSize;
        m_AvgBuffer = avgBuffer;
        m_PacketCount = packetCount;
    }

    void UpdateDeviceLists(const std::vector<AudioDevice>& captureDevices,
                           const std::vector<AudioDevice>& playbackDevices);

private:
    void RenderMainWindow();
    void RenderDeviceDiscovery();
    void RenderConnectionControls();
    void RenderAudioControls();
    void RenderVolumeMeters();
    void RenderAudioStatsMenu();

    size_t m_BufferSize = 0;
    size_t m_AvgBuffer = 0;
    size_t m_PacketCount = 0;

    bool m_ShutdownCalled = false;
    GLFWwindow* m_Window = nullptr;
    NetworkManager* m_NetworkManager = nullptr;
    AudioManager* m_AudioManager = nullptr;
    std::unique_ptr<VolumeMeter> m_InputVolumeMeter;
    std::unique_ptr<VolumeMeter> m_OutputVolumeMeter;
    // Uses fixed-size buffers for ImGui::InputText
    char m_DeviceNameBuffer[64] = "Streamer";
    char m_ManualAddressBuffer[64] = "127.0.0.1";
    int m_SelectedPeer = -1;
    int m_SelectedCaptureDevice = 0;
    int m_SelectedPlaybackDevice = 0;
    int m_ManualPort = 8889;
    bool m_ShowDiscovery = true;
    float inputLevel = 0.0f;
    float outputLevel = 0.0f;
    bool m_ShowConnection = true;
    bool m_ShowAudio = true;
    bool m_ShowVolumeMeters = false;
    bool m_ShowAudioStats = false;

    std::vector<AudioDevice> m_CachedCaptureDevices;
    std::vector<AudioDevice> m_CachedPlaybackDevices;
};
}  // namespace SoundServer