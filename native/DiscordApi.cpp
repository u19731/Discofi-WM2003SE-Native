#include "DiscordApi.hpp"

#include <winsock2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* kBrowserUserAgent =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
    "AppleWebKit/537.36 (KHTML, like Gecko) "
    "Chrome/124.0.0.0 Safari/537.36";

static std::string SanitizeTokenHeader(const std::string& rawToken)
{
    std::string token = rawToken;
    if (token.size() >= 3 &&
        (unsigned char)token[0] == 0xEF &&
        (unsigned char)token[1] == 0xBB &&
        (unsigned char)token[2] == 0xBF)
    {
        token.erase(0, 3);
    }

    size_t start = 0;
    while (start < token.size() &&
           (token[start] == ' ' || token[start] == '\t' ||
            token[start] == '\r' || token[start] == '\n'))
    {
        ++start;
    }

    size_t end = token.size();
    while (end > start &&
           (token[end - 1] == ' ' || token[end - 1] == '\t' ||
            token[end - 1] == '\r' || token[end - 1] == '\n'))
    {
        --end;
    }

    token = token.substr(start, end - start);

    if (token.size() >= 2 &&
        ((token[0] == '"' && token[token.size() - 1] == '"') ||
         (token[0] == '\'' && token[token.size() - 1] == '\'')))
    {
        token = token.substr(1, token.size() - 2);
    }

    return token;
}

static std::string Lower(const std::string& value)
{
    std::string result(value);
    for (size_t i = 0; i < result.size(); ++i)
        if (result[i] >= 'A' && result[i] <= 'Z')
            result[i] = (char)(result[i] - 'A' + 'a');
    return result;
}

static int FindHeaderEnd(const std::string& value)
{
    size_t position = value.find("\r\n\r\n");
    return position == std::string::npos ? -1 : (int)position;
}

static int ParseHttpStatusCode(const std::string& headers,
                               std::string& outStatusLine)
{
    size_t lineEnd = headers.find("\r\n");
    outStatusLine = (lineEnd == std::string::npos)
        ? headers
        : headers.substr(0, lineEnd);

    while (!outStatusLine.empty() &&
           (outStatusLine[outStatusLine.size() - 1] == '\r' ||
            outStatusLine[outStatusLine.size() - 1] == ' ' ||
            outStatusLine[outStatusLine.size() - 1] == '\t'))
    {
        outStatusLine.erase(outStatusLine.size() - 1);
    }

    size_t firstSpace = outStatusLine.find(' ');
    if (firstSpace == std::string::npos)
        return -1;

    size_t codeStart = firstSpace + 1;
    while (codeStart < outStatusLine.size() && outStatusLine[codeStart] == ' ')
        ++codeStart;

    if (codeStart >= outStatusLine.size() ||
        outStatusLine[codeStart] < '0' || outStatusLine[codeStart] > '9')
        return -1;

    return atoi(outStatusLine.c_str() + codeStart);
}

static std::string DecodeChunked(const std::string& input)
{
    std::string output;
    size_t at = 0;
    for (;;)
    {
        size_t end = input.find("\r\n", at);
        if (end == std::string::npos)
            throw std::string("Invalid chunked response from proxy.");
        std::string number = input.substr(at, end - at);
        size_t extension = number.find(';');
        if (extension != std::string::npos) number.resize(extension);
        unsigned long size = 0;
        if (number.empty()) throw std::string("Invalid chunk size from proxy.");
        for (size_t i = 0; i < number.size(); ++i)
        {
            char c = number[i];
            unsigned int digit;
            if (c >= '0' && c <= '9') digit = c - '0';
            else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
            else throw std::string("Invalid chunk size from proxy.");
            if (size > 0x0fffffffUL)
                throw std::string("Chunked response is too large.");
            size = size * 16 + digit;
        }
        at = end + 2;
        if (size == 0) return output;
        if ((size_t)size > input.size() - at || input.size() - at - size < 2)
            throw std::string("Truncated chunked response from proxy.");
        output.append(input, at, size);
        at += size;
        if (input.compare(at, 2, "\r\n") != 0)
            throw std::string("Invalid chunk terminator from proxy.");
        at += 2;
    }
}

static void ParseProxyAuthority(const std::string& proxyUrl,
                              std::string& outHost,
                              int& outPort)
{
    if (proxyUrl.compare(0, 7, "http://") != 0)
        throw std::string("The local proxy URL must begin with http://.");

    std::string authority = proxyUrl.substr(7);
    size_t slash = authority.find('/');
    if (slash != std::string::npos) authority.resize(slash);
    if (authority.empty()) throw std::string("The proxy URL has no host.");

    size_t colon = authority.rfind(':');
    outHost = colon == std::string::npos ? authority : authority.substr(0, colon);
    outPort = 80;
    if (colon != std::string::npos)
    {
        outPort = atoi(authority.substr(colon + 1).c_str());
        if (outPort < 1 || outPort > 65535)
            throw std::string("The proxy URL has an invalid port.");
    }
    if (outHost.empty()) throw std::string("The proxy URL has no host.");
}

static std::string ExtractUrlHost(const std::string& fullUrl,
                                  const std::string& fallbackHost)
{
    size_t schemePos = fullUrl.find("://");
    if (schemePos == std::string::npos) return fallbackHost;
    size_t hostStart = schemePos + 3;
    size_t hostEnd = fullUrl.find_first_of("/?#", hostStart);
    std::string auth = (hostEnd == std::string::npos)
        ? fullUrl.substr(hostStart)
        : fullUrl.substr(hostStart, hostEnd - hostStart);
    if (auth.empty()) return fallbackHost;
    size_t colon = auth.rfind(':');
    if (colon != std::string::npos) auth.resize(colon);
    return auth.empty() ? fallbackHost : auth;
}

static std::string NormalizeProxyTargetUrl(const std::string& url,
                                           bool forceHttpScheme)
{
    if (!forceHttpScheme) return url;
    if (url.compare(0, 8, "https://") == 0)
        return "http://" + url.substr(8);
    return url;
}

static std::string ExtractHeaderLocation(const std::string& headers)
{
    size_t pos = 0;
    while (pos < headers.size())
    {
        size_t lineEnd = headers.find("\r\n", pos);
        std::string line = (lineEnd == std::string::npos)
            ? headers.substr(pos)
            : headers.substr(pos, lineEnd - pos);

        if (line.size() >= 9 && Lower(line.substr(0, 9)) == "location:")
        {
            std::string val = line.substr(9);
            size_t s = 0;
            while (s < val.size() && (val[s] == ' ' || val[s] == '\t')) ++s;
            while (val.size() > s &&
                   (val[val.size() - 1] == '\r' || val[val.size() - 1] == '\n' ||
                    val[val.size() - 1] == ' ' || val[val.size() - 1] == '\t'))
            {
                val.erase(val.size() - 1);
            }
            return val.substr(s);
        }

        if (lineEnd == std::string::npos) break;
        pos = lineEnd + 2;
    }
    return "";
}

static std::string ResolveRedirectUrl(const std::string& currentUrl,
                                    const std::string& targetHost,
                                    const std::string& loc)
{
    if (loc.empty()) return "";
    if (loc.compare(0, 7, "http://") == 0 || loc.compare(0, 8, "https://") == 0)
        return loc;
    if (loc[0] == '/')
        return "http://" + targetHost + loc;

    size_t schemePos = currentUrl.find("://");
    size_t pathStart = (schemePos == std::string::npos)
        ? 0
        : currentUrl.find('/', schemePos + 3);
    if (pathStart == std::string::npos)
        return "http://" + targetHost + "/" + loc;

    size_t lastSlash = currentUrl.rfind('/');
    if (lastSlash < pathStart)
        return currentUrl.substr(0, pathStart) + "/" + loc;
    return currentUrl.substr(0, lastSlash + 1) + loc;
}

static std::string ExecuteHttpSingle(const std::string& proxyUrl,
                                    const std::string& rawRequest,
                                    size_t maxBytes,
                                    std::string* outHeaders)
{
    std::string host;
    int port = 80;
    ParseProxyAuthority(proxyUrl, host, port);

    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 0), &data) != 0)
        throw std::string("Winsock could not be initialized.");

    SOCKET socketHandle = INVALID_SOCKET;
    std::string response;
    bool failed = false;
    std::string failMessage;

    sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons((u_short)port);

    unsigned long ipAddr = inet_addr(host.c_str());
    if (ipAddr != INADDR_NONE)
    {
        address.sin_addr.s_addr = ipAddr;
    }
    else
    {
        hostent* resolved = gethostbyname(host.c_str());
        if (resolved == 0 || resolved->h_addr_list == 0 || resolved->h_addr_list[0] == 0)
        {
            failed = true;
            failMessage = "Could not resolve the proxy host.";
        }
        else
        {
            memcpy(&address.sin_addr, resolved->h_addr_list[0], resolved->h_length);
        }
    }

    if (!failed)
    {
        socketHandle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (socketHandle == INVALID_SOCKET)
        {
            failed = true;
            failMessage = "Could not create a TCP socket.";
        }
    }

    if (!failed)
    {
        int timeout = 30000;
        setsockopt(socketHandle, SOL_SOCKET, SO_RCVTIMEO,
                   (const char*)&timeout, sizeof(timeout));
        setsockopt(socketHandle, SOL_SOCKET, SO_SNDTIMEO,
                   (const char*)&timeout, sizeof(timeout));

        if (connect(socketHandle, (sockaddr*)&address, sizeof(address)) == SOCKET_ERROR)
        {
            failed = true;
            failMessage = "Could not connect to the tlsp proxy.";
        }
    }

    if (!failed)
    {
        size_t sent = 0;
        while (sent < rawRequest.size())
        {
            int amount = send(socketHandle, rawRequest.data() + sent,
                             (int)(rawRequest.size() - sent), 0);
            if (amount == SOCKET_ERROR || amount == 0)
            {
                failed = true;
                failMessage = "Could not send the HTTP request to the proxy.";
                break;
            }
            sent += amount;
        }
    }

    if (!failed)
    {
        char buffer[2048];
        for (;;)
        {
            int amount = recv(socketHandle, buffer, sizeof(buffer), 0);
            if (amount == 0) break;
            if (amount == SOCKET_ERROR)
            {
                failed = true;
                failMessage = "The HTTP response from the proxy was interrupted or timed out.";
                break;
            }
            if (response.size() + (size_t)amount > maxBytes)
            {
                failed = true;
                failMessage = "The HTTP response exceeded the safety limit.";
                break;
            }
            response.append(buffer, amount);
        }
    }

    if (socketHandle != INVALID_SOCKET) closesocket(socketHandle);
    WSACleanup();

    if (failed) throw failMessage;

    int headerEnd = FindHeaderEnd(response);
    if (headerEnd < 0)
        throw std::string("The proxy returned an invalid HTTP response.");
    std::string headers = response.substr(0, headerEnd);
    std::string responseBody = response.substr(headerEnd + 4);
    std::string lowerHeaders = Lower(headers);
    if (!responseBody.empty() &&
        lowerHeaders.find("transfer-encoding: chunked") != std::string::npos)
    {
        responseBody = DecodeChunked(responseBody);
    }

    if (outHeaders != 0)
        *outHeaders = headers;

    return responseBody;
}

DiscordApi::DiscordApi(const std::string& proxy, const std::string& token)
    : proxy_(proxy.empty() ? "http://127.0.0.1:80" : proxy),
      token_(SanitizeTokenHeader(token))
{
    if (proxy_.compare(0, 7, "http://") != 0)
        throw std::string("The local proxy URL must begin with http://.");
    if (token_.find('\r') != std::string::npos ||
        token_.find('\n') != std::string::npos)
        throw std::string("The token must not contain line breaks.");
}

JsonValue DiscordApi::Get(const std::string& path)
{
    return Request("GET", path, 0);
}

JsonValue DiscordApi::Post(const std::string& path, const std::string& body)
{
    return Request("POST", path, &body);
}

JsonValue DiscordApi::Patch(const std::string& path, const std::string& body)
{
    return Request("PATCH", path, &body);
}

void DiscordApi::Delete(const std::string& path)
{
    Request("DELETE", path, 0);
}

JsonValue DiscordApi::GetUrl(const std::string& fullUrl)
{
    std::string body = GetUrlRaw(fullUrl);
    if (body.empty()) return JsonValue();
    return JsonValue::Parse(body);
}

std::string DiscordApi::GetUrlRaw(const std::string& fullUrl)
{
    std::string currentUrl = fullUrl;
    int hops = 0;

    for (hops = 0; hops < 5; ++hops)
    {
        if (currentUrl.find('\r') != std::string::npos ||
            currentUrl.find('\n') != std::string::npos)
            throw std::string("Invalid target URL.");

        std::string targetHost = ExtractUrlHost(currentUrl, "api.github.com");
        std::string lowHost = Lower(targetHost);
        bool isDiscord = (lowHost == "discord.com" ||
                          lowHost.find(".discord.com") != std::string::npos);
        std::string wireUrl = NormalizeProxyTargetUrl(currentUrl, true);

        std::string request = "GET " + wireUrl + " HTTP/1.1\r\n";
        request += "Host: " + targetHost + "\r\n";
        request += "Accept: application/octet-stream, application/json, */*\r\n";
        request += std::string("User-Agent: ") + kBrowserUserAgent + "\r\n";
        request += "Connection: close\r\n";
        if (isDiscord && !token_.empty())
            request += "Authorization: " + token_ + "\r\n";
        request += "\r\n";

        std::string headers;
        std::string responseBody = ExecuteHttpSingle(
            proxy_, request, 8 * 1024 * 1024, &headers);

        std::string statusLine;
        int status = ParseHttpStatusCode(headers, statusLine);
        if (status < 0)
            throw std::string("The proxy returned an invalid HTTP status line.");

        if (status == 301 || status == 302 || status == 303 ||
            status == 307 || status == 308)
        {
            std::string loc = ExtractHeaderLocation(headers);
            if (loc.empty())
                throw std::string("Redirect with no Location header.");
            currentUrl = ResolveRedirectUrl(currentUrl, targetHost, loc);
            continue;
        }

        if (status < 200 || status >= 300)
            throw std::string("HTTP error ") + statusLine + ".";

        return responseBody;
    }

    throw std::string("Too many redirects while downloading update.");
}

JsonValue DiscordApi::Request(const char* method, const std::string& requestedPath,
                              const std::string* jsonBody)
{
    std::string path = requestedPath;
    if (path.empty() || path[0] != '/') path.insert(0, "/");
    if (path.find("/api/v") == std::string::npos)
        path.insert(0, "/api/v9");

    std::string body = jsonBody == 0 ? "" : *jsonBody;
    std::string fullUrl = "http://discord.com" + path;
    std::string request = std::string(method) + " " + fullUrl + " HTTP/1.1\r\n";
    request += "Host: discord.com\r\n";
    request += "Accept: application/json\r\n";
    request += std::string("User-Agent: ") + kBrowserUserAgent + "\r\n";
    request += "Connection: close\r\n";
    if (!token_.empty()) request += "Authorization: " + token_ + "\r\n";
    if (jsonBody != 0)
    {
        request += "Content-Type: application/json; charset=utf-8\r\n";
        char length[32];
        sprintf(length, "%u", (unsigned int)body.size());
        request += "Content-Length: ";
        request += length;
        request += "\r\n";
    }
    request += "\r\n";
    request += body;

    std::string headers;
    std::string responseBody = ExecuteHttpSingle(
        proxy_, request, 1024 * 1024, &headers);

    std::string statusLine;
    int status = ParseHttpStatusCode(headers, statusLine);
    if (status < 0)
        throw std::string("The proxy returned an invalid HTTP status line.");

    if (status < 200 || status >= 300)
    {
        if (!responseBody.empty())
        {
            try
            {
                JsonValue error = JsonValue::Parse(responseBody);
                const std::string& message = error.Get("message").AsString();
                if (!message.empty()) throw std::string("Discord: ") + message;
            }
            catch (const std::string& error)
            {
                if (error.compare(0, 9, "Discord: ") == 0) throw;
            }
        }
        throw std::string("Discord returned HTTP error ") + statusLine + ".";
    }
    if (responseBody.empty()) return JsonValue();
    return JsonValue::Parse(responseBody);
}
