#include "NetworkManager.h"

#include <asio/ip/host_name.hpp>
#include <asio/ip/tcp.hpp>
#include <chrono>
#include <iostream>
#include <sstream>
#include <thread>

namespace SoundServer
{
NetworkManager::NetworkManager() : m_DiscoveryRunning(false)
{
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(0, 0xFFFFFF);
    std::stringstream ss;
    ss << std::hex << distrib(gen);
    m_InstanceId = ss.str();

    std::cout << "[NetworkManager] Instance ID: " << m_InstanceId << std::endl;
}

NetworkManager::~NetworkManager()
{
    Shutdown();
}

bool NetworkManager::Initialize()
{
    std::cout << "Initializing Network Manager..." << std::endl;

    m_DiscoverySocket = std::make_unique<UDPSocket>();
    if(!m_DiscoverySocket->Initialize(DISCOVERY_PORT))
    {
        std::cerr << "Failed to initialize discovery socket" << std::endl;
        return false;
    }

    m_TCPSocket = std::make_unique<TCPSocket>();
    if(!m_TCPSocket->Listen(AUDIO_PORT))
    {
        std::cerr << "Failed to listen on audio socket on port " << AUDIO_PORT << std::endl;
        return false;
    }

    StartDiscovery();
    return true;
}

void NetworkManager::Shutdown()
{
    StopDiscovery();
    DisconnectFromPeer();

    m_DiscoverySocket.reset();
    m_TCPSocket.reset();
}

void NetworkManager::Update()
{
    auto now = std::chrono::steady_clock::now();
    std::lock_guard<std::mutex> lock(m_PeersMutex);

    auto it = m_DiscoveredPeers.begin();
    while(it != m_DiscoveredPeers.end())
    {
        if(std::chrono::duration_cast<std::chrono::seconds>(now - it->second.lastSeen).count() > 10)
        {
            it = m_DiscoveredPeers.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

void NetworkManager::StartDiscovery()
{
    if(m_DiscoveryRunning)
        return;

    m_DiscoveryRunning = true;
    m_DiscoveryThread = std::thread(&NetworkManager::DiscoveryThreadFunc, this);
}

void NetworkManager::StopDiscovery()
{
    if(!m_DiscoveryRunning)
        return;

    m_DiscoveryRunning = false;
    if(m_DiscoveryThread.joinable())
    {
        m_DiscoveryThread.join();
    }
}

void NetworkManager::BroadcastPresence(const std::string& deviceName)
{
    if(!m_DiscoverySocket || !m_DiscoveryRunning)
        return;
    if(deviceName.empty())
    {
        std::cerr << "[NetworkManager] Device name is empty, not broadcasting presence."
                  << std::endl;
        return;
    }
    std::string message = "SOUND_SERVER_PRESENCE:" + m_InstanceId + ":" + deviceName;
    std::cout << "[NetworkManager] Broadcasting presence: '" << deviceName << "' from "
              << m_DiscoverySocket->GetLocalAddress() << std::endl;
    m_DiscoverySocket->SendBroadcast(message, DISCOVERY_PORT);
}

std::vector<PeerInfo> NetworkManager::GetDiscoveredPeers() const
{
    std::lock_guard<std::mutex> lock(m_PeersMutex);
    std::vector<PeerInfo> peers;

    for(const auto& pair : m_DiscoveredPeers)
    {
        peers.push_back(pair.second);
    }

    return peers;
}

bool NetworkManager::ConnectToPeer(const std::string& address, uint16_t port)
{
    DisconnectFromPeer();
    std::cout << "[NetworkManager] Attempting to connect to peer: " << address << ":" << port
              << std::endl;

    m_ConnectedPeerAddress = address;
    m_ConnectedPeerPort = port;

    bool success = m_TCPSocket->Connect(address, port);

    if(success)
    {
        m_Connected = true;
        std::cout << "Connected to peer " << address << ":" << port << std::endl;
    }
    else
    {
        std::cerr << "Failed to connect to peer " << address << ":" << port << std::endl;
    }

    return success;
}

void NetworkManager::DisconnectFromPeer()
{
    if(!m_Connected)
        return;
    std::cout << "[NetworkManager] Disconnecting from peer: " << m_ConnectedPeerAddress << ":"
              << m_ConnectedPeerPort << std::endl;

    m_TCPSocket->Disconnect();

    m_Connected = false;
    m_ConnectedPeerAddress.clear();
    m_ConnectedPeerPort = 0;

    // After disconnecting, go back to listening state
    m_TCPSocket->Listen(AUDIO_PORT);

    std::cout << "Disconnected from peer" << std::endl;
}

bool NetworkManager::IsConnected() const
{
    return m_TCPSocket ? m_TCPSocket->IsConnected() : false;
}

void NetworkManager::SendAudioData(const void* data, size_t size)
{
    if(!m_Connected)
    {
        return;
    }

    if(m_TCPSocket)
    {
        m_TCPSocket->Send(data, size);
    }
}

void NetworkManager::SetAudioDataCallback(std::function<void(const void*, size_t)> callback)
{
    m_AudioDataCallback = callback;
    std::cout << "[NetworkManager] Audio data callback set." << std::endl;
    if(m_TCPSocket)
    {
        m_TCPSocket->SetReceiveCallback(callback);
        std::cout << "[NetworkManager] TCP receive callback set." << std::endl;
    }
}

void NetworkManager::DiscoveryThreadFunc()
{
    std::vector<char> buffer(1024);

    while(m_DiscoveryRunning)
    {
        std::string fromAddress;
        uint16_t fromPort;
        int received = m_DiscoverySocket->ReceiveFrom(
            buffer.data(), buffer.size(), fromAddress, fromPort, 100);
        if(received > 0)
        {
            std::string message(buffer.data(), received);
            HandleDiscoveryMessage(message, fromAddress, fromPort);
        }
    }
}

void NetworkManager::HandleDiscoveryMessage(const std::string& data,
                                            const std::string& fromAddress,
                                            uint16_t fromPort)
{
    const std::string prefix = "SOUND_SERVER_PRESENCE:";
    if(data.rfind(prefix, 0) == 0)
    {
        std::string content = data.substr(prefix.length());
        size_t separatorPos = content.find(':');

        if(separatorPos == std::string::npos)
        {
            std::cerr << "[Discovery] Received malformed presence message." << std::endl;
            return;
        }

        std::string receivedId = content.substr(0, separatorPos);
        std::string deviceName = content.substr(separatorPos + 1);

        if(receivedId == m_InstanceId)
        {
            return;
        }

        if(deviceName.empty())
        {
            std::cerr << "[Discovery] Received presence with empty device name from " << fromAddress
                      << std::endl;
            return;
        }

        std::lock_guard<std::mutex> lock(m_PeersMutex);
        PeerInfo& peer = m_DiscoveredPeers[fromAddress];
        peer.name = deviceName;
        peer.address = fromAddress;
        peer.port = AUDIO_PORT;
        peer.lastSeen = std::chrono::steady_clock::now();
        std::cout << "[Discovery] Found peer: " << deviceName << " at " << fromAddress << std::endl;
    }
}
}  // namespace SoundServer
