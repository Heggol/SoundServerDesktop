#pragma once

#include <memory>
#include <string>

namespace SoundServer
{
class GUIManager;
class NetworkManager;
class AudioManager;

class Application
{
public:
    Application();
    ~Application();

    void Run();

private:
    void Initialize();
    void Shutdown();
    void Cleanup();
    void Update();

    std::unique_ptr<GUIManager> m_GUIManager;
    std::unique_ptr<NetworkManager> m_NetworkManager;
    std::unique_ptr<AudioManager> m_AudioManager;

    bool m_Running = true;
};
}  // namespace SoundServer