#pragma once

#include <miniaudio.h>

#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

#include "AudioDevice.h"

namespace SoundServer
{
class GUIManager;
class AudioManager
{
public:
    AudioManager();
    ~AudioManager();

    bool Initialize();
    void Shutdown();
    void Update();

    bool StartCapture(const AudioDevice* device = nullptr);
    bool StartPlayback(const AudioDevice* device = nullptr);
    void StopCapture();
    void StopPlayback();

    std::vector<AudioDevice> GetCaptureDevices();
    std::vector<AudioDevice> GetPlaybackDevices();

    void SetCaptureDevice(const std::string& deviceId);
    void SetPlaybackDevice(const std::string& deviceId);

    void SetAudioDataCallback(std::function<void(const void*, ma_uint32)> callback);
    void SendAudioData(const void* data, ma_uint32 frameCount);

    void SetGUIManager(GUIManager* guiManager)
    {
        m_GUIManager = guiManager;
    }

    float GetInputLevel() const
    {
        return m_InputLevel;
    }
    float GetOutputLevel() const
    {
        return m_OutputLevel;
    }

    bool IsCapturing() const
    {
        return m_IsCapturing;
    }
    bool IsPlaying() const
    {
        return m_IsPlaying;
    }

private:
    static void CaptureDataCallback(ma_device* pDevice,
                                    void* pOutput,
                                    const void* pInput,
                                    ma_uint32 frameCount);
    static void PlaybackDataCallback(ma_device* pDevice,
                                     void* pOutput,
                                     const void* pInput,
                                     ma_uint32 frameCount);

    void CalculateLevel(const float* data, ma_uint32 frameCount, float& level);

    ma_context m_Context;
    ma_device m_CaptureDevice;
    ma_device m_PlaybackDevice;

    std::function<void(const void*, ma_uint32)> m_AudioDataCallback;

    mutable std::mutex m_AudioMutex;
    // Use a deque for queue-based audio buffering
    std::deque<float> m_PlaybackBuffer;

    float m_InputLevel = 0.0f;
    float m_OutputLevel = 0.0f;

    uint64_t m_LastBufferLogMs = 0;
    size_t m_BufferLogCount = 0;
    size_t m_BufferLogSum = 0;
    size_t m_PacketCount = 0;

    bool m_IsCapturing = false;
    bool m_IsPlaying = false;
    bool m_Initialized = false;
    GUIManager* m_GUIManager = nullptr;
};
}  // namespace SoundServer