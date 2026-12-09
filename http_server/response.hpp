#ifndef NETWORK_RESPONSE_H
#define NETWORK_RESPONSE_H

#include <string>
#include <map>

enum class HttpCode
{
    OK = 200,
    NOT_FOUND = 404,
    METHOD_NOT_ALLOWED = 405,
};

enum class MimeType
{
    TEXT_PLAIN,
    HTML,
};


class Response
{
public:
    Response(const std::string& version, HttpCode code);

    void AddHeader(std::string name, std::string value);

    void AddData(MimeType mimeType, std::string newData);

    std::string Serialize() const;

private:
    std::string version;
    HttpCode code;
    std::map<std::string, std::string> headers;
    std::string data;
};

#endif // NETWORK_RESPONSE_H