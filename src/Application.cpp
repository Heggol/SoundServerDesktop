#include "Application.h"

#include <chrono>
#include <iostream>
#include <thread>

#define ASIO_NO_WIN32_LEAN_AND_MEAN
#include <asio.hpp>

#include "Audio/AudioManager.h"
#include "GUI/GUIManager.h"
#include "Network/NetworkManager.h"

namespace SoundServer
{
Application::Application()
{
    Initialize();
}

Application::~Application()
{
    Shutdown();
}

void Application::Initialize()
{
    std::cout << "Initializing Sound Server ..." << std::endl;

    m_GUIManager = std::make_unique<GUIManager>();
    m_NetworkManager = std::make_unique<NetworkManager>();
    m_AudioManager = std::make_unique<AudioManager>();

    m_GUIManager->Initialize();
    m_NetworkManager->Initialize();
    m_AudioManager->Initialize();

    m_GUIManager->SetNetworkManager(m_NetworkManager.get());
    m_GUIManager->SetAudioManager(m_AudioManager.get());
    m_AudioManager->SetGUIManager(m_GUIManager.get());

    if(m_AudioManager)
    {
        m_GUIManager->UpdateDeviceLists(m_AudioManager->GetCaptureDevices(),
                                        m_AudioManager->GetPlaybackDevices());
    }

    m_AudioManager->SetAudioDataCallback(
        [this](const void* data, ma_uint32 frameCount)
        {
            if(m_NetworkManager->IsConnected())
            {
                // 2 channels, 32-bit float
                size_t sizeInBytes = frameCount * 2 * sizeof(float);
                m_NetworkManager->SendAudioData(data, sizeInBytes);
            }
        });

    m_NetworkManager->SetAudioDataCallback(
        [this](const void* data, size_t sizeInBytes)
        {
            // 2 channels, 32-bit float
            ma_uint32 frameCount = static_cast<ma_uint32>(sizeInBytes / (2 * sizeof(float)));
            m_AudioManager->SendAudioData(data, frameCount);
        });
}

void Application::Shutdown()
{
    std::cout << "Shutting down Sound Server..." << std::endl;

    if(m_AudioManager)
        m_AudioManager->Shutdown();
    if(m_NetworkManager)
        m_NetworkManager->Shutdown();
    if(m_GUIManager)
        m_GUIManager->Shutdown();
}

void Application::Run()
{
    using clock = std::chrono::high_resolution_clock;
    constexpr auto frameDuration = std::chrono::milliseconds(16);
    while(m_Running && !m_GUIManager->ShouldClose())
    {
        auto frameStart = clock::now();

        Update();

        auto frameEnd = clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(frameEnd - frameStart);

        if(elapsed < frameDuration)
            std::this_thread::sleep_for(frameDuration - elapsed);
    }
    Shutdown();
    Cleanup();
}

void Application::Cleanup()
{
    m_AudioManager.reset();
    m_NetworkManager.reset();
    m_GUIManager.reset();
}

void Application::Update()
{
    m_GUIManager->Update();
    m_NetworkManager->Update();
    m_AudioManager->Update();

    m_GUIManager->Render();
}
}  // namespace SoundServer