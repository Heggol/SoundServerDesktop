#include "TCPSocket.h"

#include <iostream>

using namespace asio;
using namespace asio::ip;

namespace SoundServer
{
TCPSocket::TCPSocket() : m_ReceiveBuffer(4096)
{
    // Start the io context on its own thread. It will wait for work.
    m_IoContextThread = std::thread([this]() { m_IoContext.run(); });
}

TCPSocket::~TCPSocket()
{
    Disconnect();
    if(m_IoContextThread.joinable())
    {
        m_IoContextThread.join();
    }
}

std::string TCPSocket::GetRemoteAddress() const
{
    if(m_Connected && m_Socket)
    {
        try
        {
            return m_Socket->remote_endpoint().address().to_string();
        }
        catch(const std::exception& e)
        {
            std::cerr << "Error getting remote address: " << e.what() << std::endl;
            return "";
        }
    }
    return "";
}

bool TCPSocket::Listen(uint16_t port)
{
    try
    {
        if(m_Acceptor)
        {
            m_Acceptor->close();
            m_Acceptor.reset();
        }
        m_Acceptor = std::make_unique<tcp::acceptor>(m_IoContext, tcp::endpoint(tcp::v4(), port));
        AsyncAccept();
        return true;
    }
    catch(const std::exception& e)
    {
        std::cerr << "TCP Listen failed: " << e.what() << std::endl;
        return false;
    }
}

bool TCPSocket::Connect(const std::string& address, uint16_t port)
{
    try
    {
        m_Socket = std::make_unique<tcp::socket>(m_IoContext);

        tcp::resolver resolver(m_IoContext);
        auto endpoints = resolver.resolve(address, std::to_string(port));

        asio::connect(*m_Socket, endpoints);
        m_Connected = true;

        AsyncRead();
        return true;
    }
    catch(const std::exception& e)
    {
        std::cerr << "TCP Connect failed: " << e.what() << std::endl;
        return false;
    }
}

void TCPSocket::Disconnect()
{
    // Stop() function posted to Io Context to ensure the threads shutdown properly
    if(!m_IoContext.stopped())
    {
        asio::post(m_IoContext, [this]() { Stop(); });
    }
}

void TCPSocket::Stop()
{
    // Function is called from Io Context thread
    if(!m_Connected && !m_Acceptor)
        return;

    m_Connected = false;

    if(m_Socket)
    {
        std::error_code ec;
        m_Socket->shutdown(tcp::socket::shutdown_both, ec);
        m_Socket->close(ec);
    }

    // If we were listening but something failed due to an error we start again
    if(m_Acceptor)
    {
        AsyncAccept();
    }
}

bool TCPSocket::Send(const void* data, size_t size)
{
    if(!m_Connected || !m_Socket)
        return false;

    try
    {
        // synchronous call from different thread of asio's write function is safe here
        asio::write(*m_Socket, asio::buffer(data, size));
        return true;
    }
    catch(const std::exception& e)
    {
        std::cerr << "TCP Send failed: " << e.what() << std::endl;
        Disconnect();
        return false;
    }
}

void TCPSocket::SetReceiveCallback(std::function<void(const void*, size_t)> callback)
{
    m_ReceiveCallback = callback;
}

void TCPSocket::AsyncAccept()
{
    if(!m_Acceptor)
        return;

    // Create new Socket from incoming connection
    m_Socket = std::make_unique<tcp::socket>(m_IoContext);

    m_Acceptor->async_accept(*m_Socket,
                             [this](const std::error_code& ec)
                             {
                                 if(!ec)
                                 {
                                     m_Connected = true;
                                     std::cout << "[TCP] New connection from "
                                               << m_Socket->remote_endpoint().address().to_string()
                                               << std::endl;
                                     AsyncRead();
                                 }
                                 else
                                 {
                                     if(m_Acceptor->is_open())
                                     {
                                         AsyncAccept();
                                     }
                                 }
                             });
}

void TCPSocket::AsyncRead()
{
    if(!m_Socket)
        return;

    m_Socket->async_read_some(asio::buffer(m_ReceiveBuffer),
                              [this](const std::error_code& ec, size_t bytes_transferred)
                              {
                                  if(!ec && bytes_transferred > 0)
                                  {
                                      if(m_ReceiveCallback)
                                      {
                                          m_ReceiveCallback(m_ReceiveBuffer.data(),
                                                            bytes_transferred);
                                      }
                                      AsyncRead();
                                  }
                                  else
                                  {
                                      std::cout << "[TCP] Disconnected." << std::endl;
                                      Stop();
                                  }
                              });
}
}  // namespace SoundServer