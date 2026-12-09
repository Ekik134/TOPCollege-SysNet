#pragma once

#include <network_common.hpp>

#include <cstring>
#include <string>
#include <vector>
#include <stdexcept>

class TcpSocket
{
public:
    TcpSocket()
    {
        sock_ = socket(AF_INET, SOCK_STREAM, 0);
        if (sock_ == INVALID_SOCKET)
            throw std::runtime_error(std::string("Error creating socket: ") + std::strerror(errno));
    }

    explicit TcpSocket(socket_t sock) : sock_(sock) {}

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    TcpSocket(TcpSocket&& other) noexcept : sock_(other.sock_)
    {
        other.sock_ = INVALID_SOCKET;
    }
    TcpSocket& operator=(TcpSocket&& other) noexcept
    {
        if (this != &other)
        {
            closeSocket();
            sock_ = other.sock_;
            other.sock_ = INVALID_SOCKET;
        }
        return *this;
    }

    virtual ~TcpSocket() { closeSocket(); }

    bool valid() const { return sock_ != INVALID_SOCKET; }

    void sendData(const std::string& data)
    {
        if (data.empty()) return;
        netsize_t sent = 0;
        while (sent < data.size())
        {
            ssize_t n = send(sock_, data.c_str() + sent,
                             static_cast<netsize_t>(data.size() - sent), 0);
            if (n <= 0)
                throw std::runtime_error(std::string("Error sending: ") + std::strerror(errno));
            sent += static_cast<netsize_t>(n);
        }
    }

    void sendData(const std::vector<char>& data)
    {
        if (data.empty()) return;
        netsize_t sent = 0;
        while (sent < data.size())
        {
            ssize_t n = send(sock_, data.data() + sent,
                             static_cast<netsize_t>(data.size() - sent), 0);
            if (n <= 0)
                throw std::runtime_error(std::string("Error sending: ") + std::strerror(errno));
            sent += static_cast<netsize_t>(n);
        }
    }

    //перегрузка для приёма строки
    bool receive(std::string& out, size_t maxLen = 64)
    {
        char buf[64];
        if (maxLen > sizeof(buf)) maxLen = sizeof(buf);
        ssize_t n = recv(sock_, buf, static_cast<netsize_t>(maxLen), 0);
        if (n <= 0) return false;
        out.assign(buf, static_cast<size_t>(n));
        return true;
    }

    //перегрузка для приёма вектора
    bool receive(std::vector<char>& out, size_t maxLen = 64)
    {
        char buf[64];
        if (maxLen > sizeof(buf)) maxLen = sizeof(buf);
        ssize_t n = recv(sock_, buf, static_cast<netsize_t>(maxLen), 0);
        if (n <= 0) return false;
        out.assign(buf, buf + n);
        return true;
    }

protected:
    socket_t sock_ = INVALID_SOCKET;

    void closeSocket()
    {
        if (sock_ != INVALID_SOCKET)
        {
            close(sock_);
            sock_ = INVALID_SOCKET;
        }
    }
};