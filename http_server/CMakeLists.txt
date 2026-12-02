# Подпроект, представляющий простое взаимодействие "один клиент - сервер"
project(client_server)

add_executable(server_http
    server.cpp
    response.cpp
)