#pragma once

#include <asio.hpp>
#include <atomic>
#include <functional>
#include <string>
#include <thread>

namespace SoundServer
{
class UDPSocket
{
public:
    UDPSocket();
    ~UDPSocket();

    bool Initialize(uint16_t port = 0);
    void Disconnect();

    bool SendBroadcast(const std::string& data, uint16_t port);

    int ReceiveFrom(void* buffer,
                    size_t maxSize,
                    std::string& fromAddress,
                    uint16_t& fromPort,
                    int timeoutMs = 0);

    void SetReceiveCallback(std::function<void(const void*, size_t)> callback);

    std::string GetLocalAddress() const;

private:
    asio::io_context m_IoContext;
    std::unique_ptr<asio::ip::udp::socket> m_Socket;

    std::function<void(const void*, size_t)> m_ReceiveCallback;

    bool m_Initialized = false;
};
}  // namespace SoundServer