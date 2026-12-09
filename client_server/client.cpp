#include <network_common.hpp>
#include "tcpsocket.hpp"

#include <iostream>
#include <string>
#include <stdexcept>

class TcpClient : private TcpSocket
{
public:
    using TcpSocket::sendData;

    TcpClient(const std::string& address, short port)
    {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        inet_pton(AF_INET, address.c_str(), &addr.sin_addr);

        int rv = connect(sock_, reinterpret_cast<sockaddr*>(&addr), sizeof(sockaddr_in));
        if (rv == -1)
            throw std::runtime_error(std::string("Error connecting to server: ") + std::strerror(errno));
    }
};

int main()
{
    Startup();

    try
    {
        std::cout << "Enter IP-address to connect to [xxx.xxx.xxx.xxx:ppppp]:" << std::endl;
        std::string line;
        std::getline(std::cin, line);

        std::string address;
        short port;
        size_t colon = line.find(':');
        if (colon == std::string::npos)
            throw std::runtime_error("Error occured: wrong IP address format");
        address = line.substr(0, colon);
        port = static_cast<short>(std::stoi(line.substr(colon + 1)));

        TcpClient client(address, port);
        std::cout << "Connected, start writing messages!" << std::endl;

        while (true)
        {
            std::getline(std::cin, line);
            if (line == ".exit" || std::cin.eof())
                break;
            client.sendData(line);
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