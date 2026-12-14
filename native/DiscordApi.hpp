#ifndef DISCOFI_DISCORD_API_HPP
#define DISCOFI_DISCORD_API_HPP

#include "Json.hpp"
#include <string>

class DiscordApi
{
public:
    DiscordApi(const std::string& proxy, const std::string& token);
    JsonValue Get(const std::string& path);
    JsonValue Post(const std::string& path, const std::string& jsonBody);
    JsonValue Patch(const std::string& path, const std::string& jsonBody);
    void Delete(const std::string& path);
    JsonValue GetUrl(const std::string& fullUrl);
    std::string GetUrlRaw(const std::string& fullUrl);

private:
    std::string proxy_;
    std::string token_;
    JsonValue Request(const char* method, const std::string& path,
                      const std::string* jsonBody);
};

#endif
