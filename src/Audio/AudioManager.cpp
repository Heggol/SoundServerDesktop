#define NOMINMAX
#include "AudioManager.h"

#include <algorithm>
#include <cstring>
#include <iostream>

#include "../GUI/GUIManager.h"

namespace SoundServer
{
uint64_t GetTimeMs()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
AudioManager::AudioManager() = default;

AudioManager::~AudioManager()
{
    Shutdown();
}

bool AudioManager::Initialize()
{
    if(m_Initialized)
        return true;

    std::cout << "[AudioManager] Initializing audio context..." << std::endl;
    ma_result result = ma_context_init(nullptr, 0, nullptr, &m_Context);
    if(result != MA_SUCCESS)
    {
        std::cerr << "[AudioManager] Failed to initialize audio context" << std::endl;
        return false;
    }

    m_Initialized = true;
    std::cout << "[AudioManager] Audio Manager initialized successfully" << std::endl;
    return true;
}

void AudioManager::Shutdown()
{
    if(!m_Initialized)
        return;
    std::cout << "[AudioManager] Shutting down audio manager..." << std::endl;
    StopCapture();
    StopPlayback();
    ma_context_uninit(&m_Context);
    m_Initialized = false;
    std::cout << "[AudioManager] Shutdown complete." << std::endl;
}

void AudioManager::Update()
{
    constexpr float decay = 0.95f;
    m_InputLevel *= decay;
    m_OutputLevel *= decay;

    uint64_t nowMs = GetTimeMs();
    m_BufferLogCount++;
    m_BufferLogSum += m_PlaybackBuffer.size();
    if(nowMs - m_LastBufferLogMs > 1000 && m_GUIManager)
    {
        size_t avgBuffer = m_BufferLogCount ? (m_BufferLogSum / m_BufferLogCount) : 0;
        m_GUIManager->UpdateAudioStats(m_PlaybackBuffer.size(), avgBuffer, m_PacketCount);
        m_LastBufferLogMs = nowMs;
        m_BufferLogCount = 0;
        m_BufferLogSum = 0;
    }
}

bool AudioManager::StartCapture(const AudioDevice* device)
{
    if(m_IsCapturing)
    {
        std::cout << "[AudioManager] Already capturing." << std::endl;
        return true;
    }
    std::cout << "[AudioManager] Starting audio capture..." << std::endl;
    ma_device_config config = ma_device_config_init(ma_device_type_capture);
    config.capture.format = ma_format_f32;
    config.capture.channels = 2;
    config.sampleRate = 44100;
    config.dataCallback = CaptureDataCallback;
    config.pUserData = this;
    if(device)
    {
        std::cout << "[AudioManager] Using device: " << device->name << std::endl;
        config.capture.pDeviceID = &device->id;
    }
    ma_result result = ma_device_init(&m_Context, &config, &m_CaptureDevice);
    if(result != MA_SUCCESS)
    {
        std::cerr << "[AudioManager] Failed to initialize capture device" << std::endl;
        return false;
    }
    result = ma_device_start(&m_CaptureDevice);
    if(result != MA_SUCCESS)
    {
        ma_device_uninit(&m_CaptureDevice);
        std::cerr << "[AudioManager] Failed to start using capture device" << std::endl;
        return false;
    }
    m_IsCapturing = true;
    std::cout << "[AudioManager] Audio capture started" << std::endl;
    return true;
}

bool AudioManager::StartPlayback(const AudioDevice* device)
{
    if(m_IsPlaying)
    {
        return true;
    }
    m_PlaybackBuffer.clear();
    std::cout << "[AudioManager] Starting audio playback..." << std::endl;
    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.format = ma_format_f32;
    config.playback.channels = 2;
    config.sampleRate = 44100;
    config.dataCallback = PlaybackDataCallback;
    config.pUserData = this;
    if(device)
    {
        std::cout << "[AudioManager] Using output device: " << device->name << std::endl;
        config.playback.pDeviceID = &device->id;
    }
    ma_result result = ma_device_init(&m_Context, &config, &m_PlaybackDevice);
    if(result != MA_SUCCESS)
    {
        std::cerr << "[AudioManager] Failed to initialize playback device" << std::endl;
        return false;
    }
    result = ma_device_start(&m_PlaybackDevice);
    if(result != MA_SUCCESS)
    {
        ma_device_uninit(&m_PlaybackDevice);
        std::cerr << "[AudioManager] Failed to start using playback device" << std::endl;
        return false;
    }
    m_IsPlaying = true;
    std::cout << "[AudioManager] Audio playback started" << std::endl;
    return true;
}

void AudioManager::StopCapture()
{
    if(!m_IsCapturing)
    {
        std::cout << "[AudioManager] StopCapture called, but not capturing." << std::endl;
        return;
    }
    std::cout << "[AudioManager] Stopping audio capture..." << std::endl;
    ma_device_uninit(&m_CaptureDevice);
    m_IsCapturing = false;
    std::cout << "[AudioManager] Audio capture stopped" << std::endl;
}

void AudioManager::StopPlayback()
{
    if(!m_IsPlaying)
    {
        return;
    }

    std::cout << "[AudioManager] Stopping audio playback..." << std::endl;
    ma_device_uninit(&m_PlaybackDevice);
    m_IsPlaying = false;
    m_PlaybackBuffer.clear();
    std::cout << "[AudioManager] Audio playback stopped" << std::endl;
}

std::vector<AudioDevice> AudioManager::GetCaptureDevices()
{
    std::vector<AudioDevice> devices;

    ma_device_info* pCaptureDeviceInfos;
    ma_uint32 captureDeviceCount;
    ma_device_info* pPlaybackDeviceInfos;
    ma_uint32 playbackDeviceCount;

    ma_result result = ma_context_get_devices(&m_Context,
                                              &pPlaybackDeviceInfos,
                                              &playbackDeviceCount,
                                              &pCaptureDeviceInfos,
                                              &captureDeviceCount);

    if(result != MA_SUCCESS)
    {
        std::cerr << "[AudioManager] GetCaptureDevices: Failed to get devices, error code: "
                  << result << std::endl;
    }
    else
    {
        std::cout << "[AudioManager] GetCaptureDevices: Found " << captureDeviceCount
                  << " Capture devices." << std::endl;
    }

    if(result == MA_SUCCESS)
    {
        for(ma_uint32 i = 0; i < captureDeviceCount; ++i)
        {
            AudioDevice device;
            device.id = pCaptureDeviceInfos[i].id;
            device.name = pCaptureDeviceInfos[i].name;
            device.isDefault = pCaptureDeviceInfos[i].isDefault;
            devices.push_back(device);
        }
    }

    return devices;
}

std::vector<AudioDevice> AudioManager::GetPlaybackDevices()
{
    std::vector<AudioDevice> devices;

    ma_device_info* pCaptureDeviceInfos;
    ma_uint32 captureDeviceCount;
    ma_device_info* pPlaybackDeviceInfos;
    ma_uint32 playbackDeviceCount;

    ma_result result = ma_context_get_devices(&m_Context,
                                              &pPlaybackDeviceInfos,
                                              &playbackDeviceCount,
                                              &pCaptureDeviceInfos,
                                              &captureDeviceCount);

    if(result != MA_SUCCESS)
    {
        std::cerr << "[AudioManager] GetPlaybackDevices: Failed to get devices, error code: "
                  << result << std::endl;
    }
    else
    {
        std::cout << "[AudioManager] GetPlaybackDevices: Found " << playbackDeviceCount
                  << " playback devices." << std::endl;
    }

    if(result == MA_SUCCESS)
    {
        for(ma_uint32 i = 0; i < playbackDeviceCount; ++i)
        {
            AudioDevice device;
            device.id = pPlaybackDeviceInfos[i].id;
            device.name = pPlaybackDeviceInfos[i].name;
            device.isDefault = pPlaybackDeviceInfos[i].isDefault;
            devices.push_back(device);
        }
    }

    return devices;
}

void AudioManager::SetAudioDataCallback(std::function<void(const void*, ma_uint32)> callback)
{
    std::lock_guard<std::mutex> lock(m_AudioMutex);
    m_AudioDataCallback = callback;
}

void AudioManager::SendAudioData(const void* data, ma_uint32 frameCount)
{
    std::lock_guard<std::mutex> lock(m_AudioMutex);

    const float* floatData = static_cast<const float*>(data);
    size_t sampleCount = frameCount * 2;  // Stereo
    // Accumulate incoming audio samples in the playback buffer
    for(size_t i = 0; i < sampleCount; ++i)
    {
        m_PlaybackBuffer.push_back(floatData[i]);
    }

    m_PacketCount++;

    CalculateLevel(floatData, frameCount, m_OutputLevel);
}

void AudioManager::CaptureDataCallback(ma_device* pDevice,
                                       void* pOutput,
                                       const void* pInput,
                                       ma_uint32 frameCount)
{
    AudioManager* pThis = static_cast<AudioManager*>(pDevice->pUserData);

    if(pInput && pThis->m_AudioDataCallback)
    {
        const float* floatData = static_cast<const float*>(pInput);
        pThis->CalculateLevel(floatData, frameCount, pThis->m_InputLevel);
        pThis->m_AudioDataCallback(pInput, frameCount);
    }

    (void)pOutput;  // Unused for capture
}

void AudioManager::PlaybackDataCallback(ma_device* pDevice,
                                        void* pOutput,
                                        const void* pInput,
                                        ma_uint32 frameCount)
{
    AudioManager* pThis = static_cast<AudioManager*>(pDevice->pUserData);
    if(!pOutput)
    {
        return;
    }

    std::lock_guard<std::mutex> lock(pThis->m_AudioMutex);

    float* outputData = static_cast<float*>(pOutput);
    size_t samplesRequested = frameCount * 2;  // Stereo
    size_t samplesAvailable = pThis->m_PlaybackBuffer.size();

    // Determine how many samples to copy
    size_t samplesToCopy = std::min(samplesRequested, samplesAvailable);

    // Copy available samples from our buffer to the output device
    for(size_t i = 0; i < samplesToCopy; ++i)
    {
        outputData[i] = pThis->m_PlaybackBuffer.front();
        pThis->m_PlaybackBuffer.pop_front();
    }

    // If our buffer ran out, fill the rest of the device's request with silence
    if(samplesToCopy < samplesRequested)
    {
        size_t samplesToSilence = samplesRequested - samplesToCopy;
        std::memset(outputData + samplesToCopy, 0, samplesToSilence * sizeof(float));
    }

    (void)pInput;
}

void AudioManager::CalculateLevel(const float* data, ma_uint32 frameCount, float& level)
{
    float sum = 0.0f;
    size_t sampleCount = frameCount * 2;  // Stereo

    for(size_t i = 0; i < sampleCount; ++i)
    {
        sum += std::abs(data[i]);
    }

    float avgLevel = sum / static_cast<float>(sampleCount);
    level = std::max(level, avgLevel);
}
}  // namespace SoundServer