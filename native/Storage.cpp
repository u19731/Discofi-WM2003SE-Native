#include "Storage.hpp"

#include <windows.h>
#include <tchar.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static std::basic_string<TCHAR> FilePath(const char* name)
{
    TCHAR path[MAX_PATH];
    DWORD length = GetModuleFileName(0, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
        throw std::string("Could not locate the application folder.");
    TCHAR* slash = _tcsrchr(path, TEXT('\\'));
    if (slash == 0) throw std::string("Could not locate the application folder.");
    slash[1] = 0;
    size_t nameLength = strlen(name);
    size_t pathLength = _tcslen(path);
    if (pathLength + nameLength + 1 > MAX_PATH)
        throw std::string("Settings file path is too long.");
    TCHAR fullPath[MAX_PATH];
    _tcscpy(fullPath, path);
    for (size_t i = 0; i < nameLength; ++i)
        fullPath[pathLength + i] = (TCHAR)name[i];
    fullPath[pathLength + nameLength] = 0;
    return std::basic_string<TCHAR>(fullPath);
}

static std::string ReadSettingFile(const char* name)
{
    std::basic_string<TCHAR> path = FilePath(name);
    HANDLE file = CreateFile(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
                             0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (file == INVALID_HANDLE_VALUE)
    {
        if (GetLastError() == ERROR_FILE_NOT_FOUND) return "";
        throw std::string("Could not read settings file ") + name + ".";
    }
    DWORD size = GetFileSize(file, 0);
    if (size == INVALID_FILE_SIZE || size > 65536)
    {
        CloseHandle(file);
        throw std::string("Settings file is too large or could not be read.");
    }
    std::string value(size, '\0');
    DWORD read = 0;
    BOOL ok = size == 0 || ::ReadFile(file, &value[0], size, &read, 0);
    CloseHandle(file);
    if (!ok || read != size)
        throw std::string("Could not read settings file ") + name + ".";
    return value;
}

static void WriteSettingFile(const char* name, const std::string& value)
{
    std::basic_string<TCHAR> path = FilePath(name);
    HANDLE file = CreateFile(path.c_str(), GENERIC_WRITE, 0, 0,
                             CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (file == INVALID_HANDLE_VALUE)
        throw std::string("Could not write settings file ") + name + ".";
    DWORD written = 0;
    BOOL ok = value.empty() || ::WriteFile(file, value.data(),
                                           (DWORD)value.size(), &written, 0);
    CloseHandle(file);
    if (!ok || written != value.size())
        throw std::string("Could not write settings file ") + name + ".";
}

static bool ParseBool01(const std::string& val, bool defVal)
{
    if (val == "1" || val == "true" || val == "TRUE") return true;
    if (val == "0" || val == "false" || val == "FALSE") return false;
    return defVal;
}

static void ApplySettingLine(const std::string& line, AppSettings& s)
{
    size_t eq = line.find('=');
    if (eq == std::string::npos) return;

    std::string key = line.substr(0, eq);
    std::string val = line.substr(eq + 1);
    while (!val.empty() && (val[val.size() - 1] == '\r' || val[val.size() - 1] == ' '))
        val.erase(val.size() - 1);

    if (key == "themeMode") s.themeMode = atoi(val.c_str());
    else if (key == "use12hTime") s.use12hTime = ParseBool01(val, s.use12hTime);
    else if (key == "autoSendTyping") s.autoSendTyping = ParseBool01(val, s.autoSendTyping);
    else if (key == "sendReplyPing") s.sendReplyPing = ParseBool01(val, s.sendReplyPing);
    else if (key == "useMarkdown") s.useMarkdown = ParseBool01(val, s.useMarkdown);
    else if (key == "messageLoadCount") s.messageLoadCount = atoi(val.c_str());
    else if (key == "checkUpdateBeforeLogin")
    {
        s.checkUpdateBeforeLogin = ParseBool01(val, s.checkUpdateBeforeLogin);
        s.hasCheckUpdateBeforeLogin = true;
    }
    else if (key == "dmPollIntervalMinutes")
    {
        int mins = atoi(val.c_str());
        if (mins == 10 || mins == 30)
            s.dmPollIntervalMinutes = mins;
    }
}

namespace Storage
{
    std::string LoadToken() { return ReadSettingFile("token.txt"); }
    void SaveToken(const std::string& value) { WriteSettingFile("token.txt", value); }

    std::string LoadProxy()
    {
        std::string value = ReadSettingFile("proxy.txt");
        return value.empty() ? "http://127.0.0.1:80" : value;
    }

    void SaveProxy(const std::string& value) { WriteSettingFile("proxy.txt", value); }

    AppSettings LoadSettings()
    {
        AppSettings s;
        s.themeMode = 1;       // Dark default for WM2003SE contrast
        s.use12hTime = false;
        s.autoSendTyping = false;
        s.sendReplyPing = true;
        s.useMarkdown = true;
        s.messageLoadCount = 12;
        s.checkUpdateBeforeLogin = false;
        s.hasCheckUpdateBeforeLogin = false;
        s.dmPollIntervalMinutes = 0;

        std::string raw = ReadSettingFile("settings.cfg");
        size_t start = 0;
        while (start < raw.size())
        {
            size_t nl = raw.find('\n', start);
            if (nl == std::string::npos) nl = raw.size();
            ApplySettingLine(raw.substr(start, nl - start), s);
            start = nl + 1;
        }

        if (s.themeMode < 0 || s.themeMode > 2) s.themeMode = 1;
        if (s.messageLoadCount != 12 && s.messageLoadCount != 20)
            s.messageLoadCount = 12;
        if (s.dmPollIntervalMinutes != 10 && s.dmPollIntervalMinutes != 30)
            s.dmPollIntervalMinutes = 0;
        return s;
    }

    void SaveSettings(const AppSettings& value)
    {
        int normalizedCount = (value.messageLoadCount == 20) ? 20 : 12;
        int normalizedPoll = (value.dmPollIntervalMinutes == 10) ? 10 : 30;

        int clampedTheme = value.themeMode;
        if (clampedTheme < 0 || clampedTheme > 2) clampedTheme = 1;

        char buf[384];
        sprintf(buf,
                "themeMode=%d\n"
                "use12hTime=%d\n"
                "autoSendTyping=%d\n"
                "sendReplyPing=%d\n"
                "useMarkdown=%d\n"
                "messageLoadCount=%d\n"
                "checkUpdateBeforeLogin=%d\n"
                "dmPollIntervalMinutes=%d\n",
                clampedTheme,
                value.use12hTime ? 1 : 0,
                value.autoSendTyping ? 1 : 0,
                value.sendReplyPing ? 1 : 0,
                value.useMarkdown ? 1 : 0,
                normalizedCount,
                value.checkUpdateBeforeLogin ? 1 : 0,
                normalizedPoll);

        WriteSettingFile("settings.cfg", std::string(buf));
    }
}
