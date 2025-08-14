#include "UDPSocket.h"

#include <iostream>

using namespace asio;
using namespace asio::ip;

namespace SoundServer
{
std::string UDPSocket::GetLocalAddress() const
{
    if(m_Socket)
    {
        try
        {
            return m_Socket->local_endpoint().address().to_string();
        }
        catch(const std::exception&)
        {
        }
    }
    return "";
}

UDPSocket::UDPSocket() {}

UDPSocket::~UDPSocket()
{
    Disconnect();
}

bool UDPSocket::Initialize(uint16_t port)
{
    try
    {
        m_Socket = std::make_unique<udp::socket>(m_IoContext, udp::endpoint(udp::v4(), port));
        m_Socket->set_option(asio::socket_base::broadcast(true));
        m_Initialized = true;
        return true;
    }
    catch(const std::exception& e)
    {
        std::cerr << "UDP Socket initialization failed: " << e.what() << std::endl;
        return false;
    }
}

void UDPSocket::Disconnect()
{
    if(m_Socket)
    {
        std::error_code ec;
        m_Socket->close(ec);
        m_Socket.reset();
    }
    m_Initialized = false;
}

bool UDPSocket::SendBroadcast(const std::string& data, uint16_t port)
{
    if(!m_Socket)
        return false;
    try
    {
        udp::endpoint broadcastEndpoint(address_v4::broadcast(), port);
        m_Socket->send_to(asio::buffer(data), broadcastEndpoint);
        return true;
    }
    catch(const std::exception& e)
    {
        std::cerr << "UDP Broadcast failed: " << e.what() << std::endl;
        return false;
    }
}

int UDPSocket::ReceiveFrom(void* buffer,
                           size_t maxSize,
                           std::string& fromAddress,
                           uint16_t& fromPort,
                           int timeoutMs)
{
    if(!m_Socket)
        return -1;
    try
    {
        udp::endpoint senderEndpoint;
        std::error_code ec;
        if(timeoutMs > 0)
        {
            m_Socket->non_blocking(true, ec);
            if(ec)
                return -1;
            auto start = std::chrono::steady_clock::now();
            while(true)
            {
                size_t bytes =
                    m_Socket->receive_from(asio::buffer(buffer, maxSize), senderEndpoint, 0, ec);
                if(!ec)
                {
                    fromAddress = senderEndpoint.address().to_string();
                    fromPort = senderEndpoint.port();
                    m_Socket->non_blocking(false, ec);
                    return static_cast<int>(bytes);
                }
                if(ec != asio::error::would_block && ec != asio::error::try_again)
                {
                    m_Socket->non_blocking(false, ec);
                    return -1;
                }
                auto now = std::chrono::steady_clock::now();
                if(std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count() >=
                   timeoutMs)
                {
                    m_Socket->non_blocking(false, ec);
                    return 0;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        }
        else
        {
            size_t bytes =
                m_Socket->receive_from(asio::buffer(buffer, maxSize), senderEndpoint, 0, ec);
            if(!ec)
            {
                fromAddress = senderEndpoint.address().to_string();
                fromPort = senderEndpoint.port();
                return static_cast<int>(bytes);
            }
            return -1;
        }
    }
    catch(const std::exception&)
    {
        return -1;
    }
}

void UDPSocket::SetReceiveCallback(std::function<void(const void*, size_t)> callback)
{
    m_ReceiveCallback = callback;
}
}  // namespace SoundServer