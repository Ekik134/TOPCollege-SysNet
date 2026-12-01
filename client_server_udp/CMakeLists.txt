# Подпроект, представляющий простое взаимодействие "один клиент - сервер"
project(client_server_udp)

add_executable(server_udp
    server.cpp
)

add_executable(client_udp
    client.cpp
)