#include <network_common.hpp>
#include "tcpsocket.hpp"

#include <iostream>
#include <string>
#include <stdexcept>

class TcpServer : private TcpSocket
{
public:
    using TcpSocket::sendData;

    TcpServer(const std::string& address, short port)
    {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        inet_pton(AF_INET, address.c_str(), &addr.sin_addr);

        int rv = bind(sock_, reinterpret_cast<sockaddr*>(&addr), sizeof(sockaddr_in));
        if (rv == -1)
            throw std::runtime_error(std::string("Error binding socket: ") + std::strerror(errno));

        rv = listen(sock_, 1);
        if (rv == -1)
            throw std::runtime_error(std::string("Error listening socket: ") + std::strerror(errno));
    }

    TcpSocket acceptClient()
    {
        socket_t client = accept(sock_, nullptr, nullptr);
        if (client == INVALID_SOCKET)
            throw std::runtime_error(std::string("Error accepting client: ") + std::strerror(errno));
        return TcpSocket(client);
    }
};

int main()
{
    Startup();

    try
    {
        std::string address = "127.0.0.1";
        short port = 12345;

        TcpServer server(address, port);
        std::cout << "Started listening connections on " << address << ":" << port << std::endl;

        TcpSocket client = server.acceptClient();

        std::string data;
        while (client.receive(data))
        {
            std::cout << data << std::endl;
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        Cleanup();
        return 1;
    }

    Cleanup();
    return 0;
}