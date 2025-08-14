#pragma once

#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "TCPSocket.h"
#include "UDPSocket.h"

namespace SoundServer
{
struct PeerInfo
{
    std::string name;
    std::string address;
    uint16_t port;
    std::chrono::steady_clock::time_point lastSeen;
};

class NetworkManager
{
public:
    NetworkManager();
    ~NetworkManager();

    bool Initialize();
    void Shutdown();
    void Update();

    void StartDiscovery();
    void StopDiscovery();
    void BroadcastPresence(const std::string& deviceName);
    std::vector<PeerInfo> GetDiscoveredPeers() const;

    bool ConnectToPeer(const std::string& address, uint16_t port);
    void DisconnectFromPeer();
    bool IsConnected() const;

    void SendAudioData(const void* data, size_t size);
    void SetAudioDataCallback(std::function<void(const void*, size_t)> callback);

    std::string GetConnectedPeerAddress() const
    {
        if(m_TCPSocket)
            return m_TCPSocket->GetRemoteAddress();
        return "";
    }

private:
    void DiscoveryThreadFunc();
    void HandleDiscoveryMessage(const std::string& data,
                                const std::string& fromAddress,
                                uint16_t fromPort);

    std::string m_InstanceId;

    std::unique_ptr<UDPSocket> m_DiscoverySocket;
    std::unique_ptr<TCPSocket> m_TCPSocket;

    std::thread m_DiscoveryThread;
    std::atomic<bool> m_DiscoveryRunning;

    mutable std::mutex m_PeersMutex;
    std::map<std::string, PeerInfo> m_DiscoveredPeers;

    std::function<void(const void*, size_t)> m_AudioDataCallback;

    std::string m_ConnectedPeerAddress;
    uint16_t m_ConnectedPeerPort = 0;
    bool m_Connected = false;

    static constexpr uint16_t DISCOVERY_PORT = 8888;
    static constexpr uint16_t AUDIO_PORT = 8889;
};
}  // namespace SoundServer