#include "response.hpp"
#include <string>
#include <sstream>
#include <unordered_map>

namespace
{

#define ENUM_TO_STRING_CASE(x) case x: return #x 

std::string HttpCodeToString(HttpCode code)
{
    using enum HttpCode;
    switch (code)
    {
    ENUM_TO_STRING_CASE(OK);
    ENUM_TO_STRING_CASE(NOT_FOUND);
    ENUM_TO_STRING_CASE(METHOD_NOT_ALLOWED);
    default:
        throw std::exception{};
    }
}

#undef ENUM_TO_STRING_CASE

std::string MimeTypeToString(MimeType type)
{
    using enum MimeType;
    static const std::unordered_map<MimeType, std::string> conv{
        { TEXT_PLAIN, "text/plain" },
        { HTML, "text/html"},
    };

    return conv.at(type);
}

} // namespace


Response::Response(const std::string& version, HttpCode code)
    : version(version)
    , code(code)
{
    headers.emplace("Host", "127.0.0.1:8080");
}

void Response::AddHeader(std::string name, std::string value)
{
    headers.emplace(std::move(name), std::move(value));
}

void Response::AddData(MimeType mimeType, std::string newData)
{
    headers.emplace("Content-Type", MimeTypeToString(mimeType));
    this->data.swap(newData); 
}

std::string Response::Serialize() const
{
    std::ostringstream allData;
    allData << version << " " << static_cast<int>(code) << " " << HttpCodeToString(code) << "\n";
    for (const auto& [name, value] : headers)
    {
        allData << name << ": " << value << "\n";
    }
    allData << "\n" << data;
    return allData.str();
}