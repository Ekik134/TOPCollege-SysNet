// Это реализация сервера. Для него необходимо:
// - создать файловый дескриптор сокета
// - закрепить сетевой адрес за сокетом
// - начать прослушивание сокета
// - принять соединение
// - читать/писать данные по сокету принятного соединения

#include <network_common.hpp>
#include <polling.hpp>

#include <iostream>
#include <cstring>
#include <vector>
#include <string>
#include <algorithm>


std::string determine_winner(char move1, char move2)
{
    if (move1 == move2) return "draw";
    if ((move1 == 'r' && move2 == 's') || 
        (move1 == 's' && move2 == 'p') || 
        (move1 == 'p' && move2 == 'r')) 
    {
        return "win";
    }
    return "lose";
}

std::string move_name(char move) {
    if (move == 'r') return "Rock";
    if (move == 'p') return "Paper";
    if (move == 's') return "Scissors";
    return "Unknown";
}

int main()
{
    Startup();

    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET)
    {
        std::cerr << "Error creating socket: " << std::strerror( errno ) << std::endl;
        return 1;
    }

    std::string address = "127.0.0.1";
    short port = 12345;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, address.c_str(), &addr.sin_addr);

    int rv = bind(sock, reinterpret_cast< sockaddr* >( &addr ), sizeof(sockaddr_in));
    if (rv == -1)
    {
        std::cerr << "Error binding socket: " << std::strerror( errno ) << std::endl;
        close(sock);
        return 1;
    }

    rv = listen(sock, 2); 
    if (rv == -1)
    {
        std::cerr << "Error listening socket: " << std::strerror( errno ) << std::endl;
        close(sock);
        return 1;
    }

    std::cout << "Started listening connections on " << address << ":" << port << std::endl;

    std::vector<pollfd_t> pollStruct { { .fd = sock, .events = POLLIN, .revents = 0 } };
    std::vector<char> playerMoves;
    char data[64];

    while (true)
    {
        int n = poll(pollStruct.data(), static_cast<int>(pollStruct.size()), -1);
        
        if (n > 0)
        {
            if (pollStruct[0].revents & POLLIN)
            {
                sockaddr_in clientAddress{ .sin_family = AF_INET, .sin_port = 0, .sin_addr = {}, .sin_zero = {}};
                socklen_t socklen = sizeof(sockaddr_in);

                socket_t client = accept(sock, reinterpret_cast<sockaddr*>(&clientAddress), &socklen);
                if (client == INVALID_SOCKET)
                {
                    int err = WSAGetLastError();
                    if (err != WSAECONNRESET) {
                        std::cerr << "Error accepting client: " << err << std::endl;
                    }
                    continue; 
                }
                std::cout << "Connected new player! (fd: " << client << ")" << std::endl;
                pollStruct.push_back(pollfd{ .fd = client, .events = POLLIN, .revents = 0 });
            }

            for (size_t i = 1; i < pollStruct.size(); ++i)
            {
                if (pollStruct[i].fd == INVALID_SOCKET) continue;

                if (pollStruct[i].revents & POLLIN)
                {
                    ssize_t bytes = recv(pollStruct[i].fd, data, static_cast<netsize_t>(sizeof(data) - 1), 0);
                    if (bytes <= 0)
                    {
                        std::cout << "Player (fd: " << pollStruct[i].fd << ") disconnected." << std::endl;
                        close(pollStruct[i].fd);
                        pollStruct[i].fd = INVALID_SOCKET;
                        continue;
                    }

                    data[bytes] = '\0';
                    std::cout << "Received move from player (fd: " << pollStruct[i].fd << "): " << data[0] << std::endl;
                    playerMoves.push_back(data[0]);

                    if (playerMoves.size() == 2 && pollStruct.size() >= 3)
                    {
                        char move1 = playerMoves[0];
                        char move2 = playerMoves[1];

                        std::string result1 = determine_winner(move1, move2);
                        std::string result2 = (result1 == "win") ? "lose" : (result1 == "lose" ? "win" : "draw");

                        std::cout << "\nRESULT\n" << std::endl;
                        std::cout << "Player 1 played: " << move_name(move1) << std::endl;
                        std::cout << "Player 2 played: " << move_name(move2) << std::endl;
                        
                        if (result1 == "win") std::cout << "WINNER: Player 1" << std::endl;
                        else if (result2 == "win") std::cout << "WINNER: Player 2" << std::endl;
                        else std::cout << "WINNER: Draw!" << std::endl;
                        // -----------------------------------

                        int playersFound = 0;
                        for (size_t j = 1; j < pollStruct.size() && playersFound < 2; ++j)
                        {
                            if (pollStruct[j].fd != INVALID_SOCKET)
                            {
                                std::string res = (playersFound == 0) ? result1 : result2;
                                send(pollStruct[j].fd, res.c_str(), static_cast<netsize_t>(res.size()), 0);
                                
                                close(pollStruct[j].fd);
                                pollStruct[j].fd = INVALID_SOCKET;
                                playersFound++;
                            }
                        }

                        playerMoves.clear();
                        break; 
                    }
                }
                else if (pollStruct[i].revents & (POLLERR | POLLHUP | POLLNVAL))
                {
                    close(pollStruct[i].fd);
                    pollStruct[i].fd = INVALID_SOCKET;
                }
            }
        }
        else if (n < 0)
        {
            std::cerr << "poll interrupted or error" << std::endl;
            break;
        }
    }

    close(sock);
    Cleanup();
    return 0;
}