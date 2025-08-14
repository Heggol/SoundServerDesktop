#pragma once

#define ASIO_NO_WIN32_LEAN_AND_MEAN
#include <asio.hpp>
#include <atomic>
#include <functional>
#include <string>
#include <thread>
#include <vector>

namespace SoundServer
{
class TCPSocket
{
public:
    TCPSocket();
    ~TCPSocket();

    bool Listen(uint16_t port);
    bool Connect(const std::string& address, uint16_t port);
    void Disconnect();

    bool Send(const void* data, size_t size);

    void SetReceiveCallback(std::function<void(const void*, size_t)> callback);

    bool IsConnected() const
    {
        return m_Connected;
    }

    std::string GetRemoteAddress() const;

private:
    void AsyncAccept();
    void AsyncRead();
    void Stop();

    asio::io_context m_IoContext;
    std::unique_ptr<asio::ip::tcp::socket> m_Socket;
    std::unique_ptr<asio::ip::tcp::acceptor> m_Acceptor;
    std::thread m_IoContextThread;

    std::vector<char> m_ReceiveBuffer;

    std::function<void(const void*, size_t)> m_ReceiveCallback;

    std::atomic<bool> m_Connected = false;
};
}  // namespace SoundServer
