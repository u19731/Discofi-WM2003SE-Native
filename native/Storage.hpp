#ifndef DISCOFI_STORAGE_HPP
#define DISCOFI_STORAGE_HPP

#include <string>

struct AppSettings
{
    int themeMode;        // 0 = System, 1 = Dark, 2 = Black
    bool use12hTime;
    bool autoSendTyping;
    bool sendReplyPing;
    bool useMarkdown;
    int messageLoadCount;
    bool checkUpdateBeforeLogin;
};

namespace Storage
{
    std::string LoadToken();
    void SaveToken(const std::string& value);
    std::string LoadProxy();
    void SaveProxy(const std::string& value);
    AppSettings LoadSettings();
    void SaveSettings(const AppSettings& value);
}

#endif
