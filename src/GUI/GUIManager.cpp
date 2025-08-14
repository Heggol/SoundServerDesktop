#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <imgui.h>

#define ASIO_NO_WIN32_LEAN_AND_MEAN
#include <asio.hpp>
#include <iostream>
#include <vector>

#include "../Audio/AudioManager.h"
#include "../Network/NetworkManager.h"
#include "GUIManager.h"
#include "VolumeMeter.h"

namespace SoundServer
{
GUIManager::~GUIManager()
{
    Shutdown();
}

GUIManager::GUIManager()
{
    m_InputVolumeMeter = std::make_unique<VolumeMeter>("Input");
    m_OutputVolumeMeter = std::make_unique<VolumeMeter>("Output");
    if(m_AudioManager)
    {
        m_CachedCaptureDevices = m_AudioManager->GetCaptureDevices();
        m_CachedPlaybackDevices = m_AudioManager->GetPlaybackDevices();
    }
}

void GUIManager::UpdateDeviceLists(const std::vector<AudioDevice>& captureDevices,
                                   const std::vector<AudioDevice>& playbackDevices)
{
    m_CachedCaptureDevices = captureDevices;
    m_CachedPlaybackDevices = playbackDevices;
}

void GUIManager::RenderVolumeMeters()
{
    ImGui::Begin("Volume Meters");
    if(m_InputVolumeMeter)
    {
        ImGui::Text("Input Volume Meter");
        m_InputVolumeMeter->Render(inputLevel);
    }
    ImGui::SameLine();
    if(m_OutputVolumeMeter)
    {
        ImGui::Text("Output Volume Meter");
        m_OutputVolumeMeter->Render(outputLevel);
    }

    ImGui::End();
}

void GUIManager::RenderAudioStatsMenu()
{
    ImGui::Begin("Audio Stats Menu");
    ImGui::Text("Playback Buffer: %zu samples", m_BufferSize);
    if(m_BufferSize < 200)
    {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1, 0, 0, 1), "[!] Buffer underrun risk!");
    }
    else if(m_BufferSize > 44100 * 2)
    {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1, 0, 0, 1), "[!] Buffer overflow risk!");
    }
    ImGui::Text("Avg Buffer (last sec): %zu samples", m_AvgBuffer);
    ImGui::Text("Packets Received: %zu", m_PacketCount);
    ImGui::End();
}

bool GUIManager::Initialize()
{
    if(!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return false;
    }

    const char* glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    m_Window = glfwCreateWindow(1280, 720, "Sound Server", nullptr, nullptr);
    if(m_Window == nullptr)
    {
        std::cerr << "Failed to create GLFW window" << std::endl;
        return false;
    }

    glfwMakeContextCurrent(m_Window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(m_Window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    m_InputVolumeMeter = std::make_unique<VolumeMeter>("Input");
    m_OutputVolumeMeter = std::make_unique<VolumeMeter>("Output");

    if(m_AudioManager)
    {
        m_CachedCaptureDevices = m_AudioManager->GetCaptureDevices();
        m_CachedPlaybackDevices = m_AudioManager->GetPlaybackDevices();
    }

    std::cout << "[GUI Manager] GUI Manager initialized successfully" << std::endl;
    return true;
}

void GUIManager::Shutdown()
{
    if(m_ShutdownCalled)
        return;
    m_ShutdownCalled = true;

    m_InputVolumeMeter.reset();
    m_OutputVolumeMeter.reset();

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    if(m_Window)
    {
        glfwDestroyWindow(m_Window);
        m_Window = nullptr;
    }
    glfwTerminate();
}

void GUIManager::Update()
{
    glfwPollEvents();
    if(m_AudioManager)
    {
        inputLevel = m_AudioManager->GetInputLevel();
        outputLevel = m_AudioManager->GetOutputLevel();
    }
}

void GUIManager::Render()
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    RenderMainWindow();

    ImGui::Render();
    int display_w, display_h;
    glfwGetFramebufferSize(m_Window, &display_w, &display_h);
    glViewport(0, 0, display_w, display_h);
    glClearColor(0.45f, 0.55f, 0.60f, 1.00f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    glfwSwapBuffers(m_Window);
}

bool GUIManager::ShouldClose() const
{
    return m_Window ? glfwWindowShouldClose(m_Window) : true;
}

void GUIManager::RenderMainWindow()
{
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
                                    ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                    ImGuiWindowFlags_NoBringToFrontOnFocus |
                                    ImGuiWindowFlags_NoNavFocus;

    ImGui::Begin("Main Window", nullptr, window_flags);
    ImGui::PopStyleVar(2);

    if(ImGui::BeginMenuBar())
    {
        if(ImGui::BeginMenu("View"))
        {
            ImGui::MenuItem("Device Discovery", nullptr, &m_ShowDiscovery);
            ImGui::MenuItem("Connection", nullptr, &m_ShowConnection);
            ImGui::MenuItem("Audio Controls", nullptr, &m_ShowAudio);
            ImGui::MenuItem("Volume Meters", nullptr, &m_ShowVolumeMeters);
            ImGui::MenuItem("Audio Stats", nullptr, &m_ShowAudioStats);
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }

    if(m_ShowDiscovery)
        RenderDeviceDiscovery();

    if(m_ShowConnection)
        RenderConnectionControls();

    if(m_ShowAudio)
        RenderAudioControls();

    if(m_ShowVolumeMeters)
        RenderVolumeMeters();

    if(m_ShowAudioStats)
        RenderAudioStatsMenu();

    ImGui::End();
}

void GUIManager::RenderDeviceDiscovery()
{
    if(ImGui::CollapsingHeader("Device Discovery", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::InputText("Device Name", m_DeviceNameBuffer, sizeof(m_DeviceNameBuffer));

        if(ImGui::Button("Broadcast Presence") && m_NetworkManager)
        {
            m_NetworkManager->BroadcastPresence(m_DeviceNameBuffer);
        }

        ImGui::Separator();

        if(m_NetworkManager)
        {
            auto peers = m_NetworkManager->GetDiscoveredPeers();

            ImGui::Text("Discovered Devices (%zu):", peers.size());

            if(ImGui::BeginListBox("##peers", ImVec2(-1, 100)))
            {
                for(int i = 0; i < static_cast<int>(peers.size()); ++i)
                {
                    const auto& peer = peers[i];
                    bool isSelected = (m_SelectedPeer == i);

                    std::string label =
                        peer.name + " (" + peer.address + ":" + std::to_string(peer.port) + ")";
                    if(ImGui::Selectable(label.c_str(), isSelected))
                    {
                        m_SelectedPeer = i;
                    }
                }
                ImGui::EndListBox();
            }
        }
    }
}

void GUIManager::RenderConnectionControls()
{
    if(ImGui::CollapsingHeader("Connection", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::InputText("Address", m_ManualAddressBuffer, sizeof(m_ManualAddressBuffer));
        ImGui::InputInt("Port", &m_ManualPort);

        ImGui::Separator();

        bool connected = m_NetworkManager ? m_NetworkManager->IsConnected() : false;

        if(!connected)
        {
            if(ImGui::Button("Connect to Selected") && m_NetworkManager && m_SelectedPeer >= 0)
            {
                auto peers = m_NetworkManager->GetDiscoveredPeers();
                if(m_SelectedPeer < static_cast<int>(peers.size()))
                {
                    const auto& peer = peers[m_SelectedPeer];
                    m_NetworkManager->ConnectToPeer(peer.address, peer.port);
                }
            }

            ImGui::SameLine();

            if(ImGui::Button("Connect Manual") && m_NetworkManager)
            {
                m_NetworkManager->ConnectToPeer(m_ManualAddressBuffer,
                                                static_cast<uint16_t>(m_ManualPort));
            }
            ImGui::TextColored(ImVec4(1, 0, 0, 1), "Not connected");
        }
        else
        {
            if(ImGui::Button("Disconnect") && m_NetworkManager)
            {
                m_NetworkManager->DisconnectFromPeer();
            }

            ImGui::SameLine();
            ImGui::TextColored(ImVec4(0, 1, 0, 1),
                               "Connected to: %s",
                               m_NetworkManager->GetConnectedPeerAddress().c_str());
        }
    }
}

void GUIManager::RenderAudioControls()
{
    if(ImGui::Button("Refresh Devices"))
    {
        if(m_AudioManager)
        {
            UpdateDeviceLists(m_AudioManager->GetCaptureDevices(),
                              m_AudioManager->GetPlaybackDevices());
        }
    }
    if(ImGui::CollapsingHeader("Audio Controls", ImGuiTreeNodeFlags_DefaultOpen))
    {
        if(!m_AudioManager)
            return;

        bool capturing = m_AudioManager->IsCapturing();
        bool playing = m_AudioManager->IsPlaying();

        if(!capturing)
        {
            if(ImGui::Button("Start Capture"))
            {
                if(!m_CachedCaptureDevices.empty() && m_SelectedCaptureDevice >= 0 &&
                   m_SelectedCaptureDevice < (int)m_CachedCaptureDevices.size())
                {
                    m_AudioManager->StartCapture(&m_CachedCaptureDevices[m_SelectedCaptureDevice]);
                }
                else
                {
                    m_AudioManager->StartCapture(nullptr);
                }
            }
        }
        else
        {
            if(ImGui::Button("Stop Capture"))
            {
                m_AudioManager->StopCapture();
            }
        }

        ImGui::SameLine();

        if(!playing)
        {
            if(ImGui::Button("Start Playback"))
            {
                if(!m_CachedPlaybackDevices.empty() && m_SelectedPlaybackDevice >= 0 &&
                   m_SelectedPlaybackDevice < (int)m_CachedPlaybackDevices.size())
                {
                    m_AudioManager->StartPlayback(
                        &m_CachedPlaybackDevices[m_SelectedPlaybackDevice]);
                }
                else
                {
                    m_AudioManager->StartPlayback(
                        nullptr);  // Fallback to default (very likely right now :/)
                }
            }
        }
        else
        {
            if(ImGui::Button("Stop Playback"))
            {
                m_AudioManager->StopPlayback();
            }
        }

        ImGui::Separator();

        ImGui::Text("Capture Devices:");
        std::vector<const char*> captureDeviceNames;
        for(const auto& device : m_CachedCaptureDevices)
            captureDeviceNames.push_back(device.name.c_str());
        ImGui::Combo("Select Capture Device",
                     &m_SelectedCaptureDevice,
                     captureDeviceNames.data(),
                     static_cast<int>(captureDeviceNames.size()));

        ImGui::Text("Playback Devices:");
        std::vector<const char*> playbackDeviceNames;
        for(const auto& device : m_CachedPlaybackDevices)
            captureDeviceNames.push_back(device.name.c_str());
        ImGui::Combo("Select Playback Device",
                     &m_SelectedPlaybackDevice,
                     playbackDeviceNames.data(),
                     static_cast<int>(playbackDeviceNames.size()));
    }
    ImGui::Separator();
    if(ImGui::Button("Show Volume Meters Window"))
    {
        m_ShowVolumeMeters = true;
    }
    ImGui::SameLine();
    if(ImGui::Button("Show stats window"))
    {
        m_ShowAudioStats = true;
    }
}
}  // namespace SoundServer