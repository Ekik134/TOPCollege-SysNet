// Это реализация сервера HTTP. Для него необходимо:
// - реализация сервера на основе протокола TCP
// - основной порт HTTP: 80, дополнительный (8080)
// - протокол HTTP - текстовый
//
// Формат:
// Имеется три секции: REQ/RES LINE, HEADERS, BODY
// 1) В первой строке (первой секции) указываются через пробел следующие данные.
//    Для запроса (REQ - Request):
//    - Запрос HTTP (GET/POST/PATCH/PUT/DELETE/...)
//    - Маршрут, URI - Unified Resource Identifier (текстовая строка в формате пути, начинающаяся со /)
//    - Версия HTTP (HTTP/2, HTTP/3, HTTP/1)
//    Для ответа (RES - Response):
//    - Версия HTTP (дублируется из REQ)
//    - Статус HTTP (ответ в числовом виде):
//      1) 100 - информационные сообщения
//      2) 200 - успешные ответы
//      3) 300 - перенаправления
//      4) 400 - ошибки клиента 
//      5) 500 - ошибки сервера
//    - (дополнительно) текстовая расшифровка статуса
// 2) N строк в формате Name: Value - заголовки
//    - Обязательно: Host: <...>
//    - Другие: Content-Type: <...>
//    - !!! После заголовков идет пустая строка ВСЕГДА.
// 3) (необязательно) Тело - произвольный текст 

#include "response.hpp"

#include <polling.hpp>
#include <network_common.hpp>

#include <iostream>
#include <cstring>
#include <csignal>
#include <string>
#include <sstream>
#include <format>

#if defined(_WIN32) || defined(WIN32)
using sockopt_t = char;
#else
using sockopt_t = int;
#endif

volatile bool run = true;

// Здесь можно подобрать таймаут по желанию, хотя это не очень хороший способ обработки HTTP
constexpr int maxRecvTimeout = 1000;

int main()
{
    auto stopHandler = [](int){ run = false; };
    std::signal(SIGINT, stopHandler);
    std::signal(SIGTERM, stopHandler);

    Startup();

    // Создаем файловый дескриптор сокета:
    // - AF_INET означает "Address Family - internet IPv4"
    // - SOCK_STREAM - это потоковый сокет, для взаимодействия по сети будет использоваться
    //                 протокол транспортного уровня TCP (выполняется контроль передачи)
    // - 0 - протокол выбирается автоматически, однако можно указать что-либо конкретное
    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1)
    {
        std::cerr << "Error creating socket: " << std::strerror( errno ) << std::endl;
        return 1;
    }

    // Задаем адрес сервера, по которому будет закреплен сокет 
    // Например, 127.0.0.1:8080
    // По хорошему, этот адрес должен быть не петлей, но для теста сойдет
    std::string address = "127.0.0.1";
    short port = 8080;

    // Этими действиями мы преобразуем адрес к нужному внутреннему представлению
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    // Обратите внимание на функцию htons - она расшифровывается как
    // Host TO Network Short - перевести порядок следования байт в числе типа short из хостового в сетевой
    // Сетевой порядок следования байт - это Big Endian, а на хосте с архитектурой x86 - Little Endian.
    addr.sin_port = htons(port);
    inet_pton(AF_INET, address.c_str(), &addr.sin_addr);

    const sockopt_t opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // Закрепляем сокет сервера за переданным адресом
    int rv = bind(sock, reinterpret_cast< sockaddr* >( &addr ), sizeof(sockaddr_in));
    if (rv == -1)
    {
        std::cerr << "Error binding socket: " << std::strerror( errno ) << std::endl;
        close(sock); // При любой ошибке и дальше нужно сначала закрыть сокет, а потом выйти
        return 1;
    }

    // Прослушиваем сокет на наличие ожидающих обработки подключений
    // Второй аргумент здесь - это максимальное количество ожидаемых подключений в очереди
    rv = listen(sock, 1);
    if (rv == -1)
    {
        std::cerr << "Error listening socket: " << std::strerror( errno ) << std::endl;
        close(sock);
        return 1;
    }

    std::cout << "Started listening connections on " << address << ":" << port << std::endl;

    pollfd psock{ .fd = sock, .events = POLLIN, .revents = 0 };
    while (run)
    {
        // Ожидаем хотя бы одно подключение на сервер, если такого нет - ждем, если мы вышли с ошибкой,
        // то нужно прервать работу сервера
        if (poll(&psock, 1, -1) == -1)
        {
            run = false;
            break;
        }

        // Принимаем подключение
        // Два следующих аргумента нужны для сохранения адреса подключившегося клиента, мы их не используем
        socket_t client = accept(sock, nullptr, nullptr);
        if (client == INVALID_SOCKET)
        {
            std::cerr << "Error accepting client: " << std::strerror( errno ) << std::endl;
            close(sock);
            return 1;
        }

        std::cout << "Connected client!" << std::endl;

        std::string allData;
        allData.reserve( 256 );
        char buffer[256];

        pollfd ps{ .fd = client, .events = POLLIN, .revents = 0 };
        while (poll(&ps, 1, maxRecvTimeout) > 0)
        {
            // Принимаем данные с клиента с помощью recv
            // В Unix для тех же целей можно использовать read()
            ssize_t bytes = recv(client, buffer, static_cast<netsize_t>(sizeof(buffer)), 0);
            if (bytes <= 0)
            {
                break;
            }

            allData.append(buffer, bytes);
        }

        std::istringstream ss(allData);
        std::string requestLine;
        std::getline(ss, requestLine);

        std::istringstream req(requestLine);
        std::string request;
        std::string uri;
        std::string version;
        req >> request >> uri >> version;

        std::cout << "Requested: " << request << ", route: " << uri << ", with version = " << version << std::endl;

        std::string data;
        if (request != "GET")
        {
            std::cerr << "Incorrect request!" << std::endl;
            Response res(version, HttpCode::METHOD_NOT_ALLOWED);
            data = res.Serialize();
        }
        else
        {
            std::cerr << "Creating OK response!" << std::endl;
            Response res(version, HttpCode::OK);
            res.AddData(MimeType::HTML, std::format(
            R"(
<!DOCTYPE html>
<html>
    <head>
        <title>Test Page</title>
        <meta charset="UTF-8" />
    </head>
    <body>
        <h1 style="color: red">Hello!</h1>
        <p>This is a text paragraph!</p>
        <p>{}</p>
    </body>
</html>
            )", "Data: user requested " + uri + ", handled!"));
            data = res.Serialize();
        }

        size_t totalSent = 0;
        while (totalSent < data.size())
        {
            ssize_t bytes = send(client, data.c_str() + totalSent, data.size() - totalSent, 0);
            if (bytes <= 0)
            {
                std::cerr << "Error: " << std::strerror(errno) << std::endl;
            }
            totalSent += static_cast<size_t>(bytes);
        }

        close(client);
    }

    // Закрываем сокет, вместе с ним соединение
    close(sock);

    Cleanup();
    return 0;
}