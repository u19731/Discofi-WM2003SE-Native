#include <windows.h>
#include <aygshell.h>
#include <commctrl.h>
#include <shellapi.h>
#include <tchar.h>
#include <stdio.h>
#include <string>
#include <vector>
#include <utility>

#if defined(_WIN32_WCE)
#include <typeinfo>

type_info::~type_info() {}
#endif

#define DISCOFI_STR_HELPER(x) #x
#define DISCOFI_STR(x) DISCOFI_STR_HELPER(x)

#ifndef DISCOFI_VERSION_TOKEN
#define DISCOFI_VERSION_TOKEN BETA
#endif

#define DISCOFI_APP_VERSION_A DISCOFI_STR(DISCOFI_VERSION_TOKEN)

#ifndef TBSTYLE_LIST
#define TBSTYLE_LIST 0x1000
#endif
#ifndef VK_TSOFT1
#define VK_TSOFT1 0x70
#endif
#ifndef VK_TSOFT2
#define VK_TSOFT2 0x71
#endif
#ifndef VK_APP1
#define VK_APP1 0xC1
#endif
#ifndef VK_APP2
#define VK_APP2 0xC2
#endif
#ifndef VK_APP3
#define VK_APP3 0xC3
#endif
#ifndef VK_APP4
#define VK_APP4 0xC4
#endif
#ifndef I_IMAGENONE
#define I_IMAGENONE (-2)
#endif
#ifndef TBIF_TEXT
#define TBIF_TEXT 0x00000002
#endif
#ifndef TBIF_STATE
#define TBIF_STATE 0x00000004
#endif
#ifndef SHCMBM_OVERRIDEKEY
#define SHCMBM_OVERRIDEKEY (WM_USER + 403)
#endif
#ifndef SHMBOF_NODEFAULT
#define SHMBOF_NODEFAULT 0x00000001
#endif
#ifndef SHMBOF_NOTIFY
#define SHMBOF_NOTIFY 0x00000002
#endif
#ifndef SHFS_SHOWTASKBAR
#define SHFS_SHOWTASKBAR 0x0001
#endif
#ifndef WM_SYSCOLORCHANGE
#define WM_SYSCOLORCHANGE 0x0015
#endif

#define WM_ASYNC_DONE (WM_APP + 1)
#define WM_DM_CHECK_DONE (WM_APP + 2)
#define ID_TIMER_DM_CHECK 501

#include "DiscordApi.hpp"
#include "Storage.hpp"

typedef std::basic_string<TCHAR> TString;

enum ThemeModeId
{
    THEME_SYSTEM = 0,
    THEME_DARK = 1,
    THEME_BLACK = 2
};

struct Guild
{
    std::string id;
    std::string name;
};

struct Channel
{
    std::string id;
    std::string name;
    std::string categoryName;
    bool isDm;
    bool canSend;
    std::string lockReason;
};

struct AttachmentInfo
{
    std::string filename;
    std::string url;
    std::string sizeStr;
};

struct EmbedInfo
{
    std::string title;
    std::string description;
};

struct ReactionInfo
{
    std::string label;
    int count;
};

struct MentionEntry
{
    std::string id;
    std::string displayName;
};

struct Message
{
    std::string id;
    std::string authorId;
    std::string author;
    std::string content;
    std::string replyToId;
    std::string replyAuthor;
    bool edited;
    bool showAuthor;
    std::vector<AttachmentInfo> attachments;
    std::vector<EmbedInfo> embeds;
    std::vector<ReactionInfo> reactions;
    std::vector<MentionEntry> mentions;
};

enum AsyncOpType
{
    ASYNC_NONE = 0,
    ASYNC_GUILDS,
    ASYNC_CHANNELS,
    ASYNC_MESSAGES,
    ASYNC_SEND,
    ASYNC_EDIT,
    ASYNC_DELETE,
    ASYNC_CHECK_UPDATE,
    ASYNC_DOWNLOAD_UPDATE,
    ASYNC_SEARCH_MEMBERS
};

struct AsyncJobResult
{
    AsyncOpType op;
    bool ok;
    std::string error;
    std::vector<Guild> guilds;
    std::vector<Channel> channels;
    std::vector<Message> messages;
    std::vector<MentionEntry> members;
    bool selectNewest;
    bool notifyOnNew;
    std::string focusMessageId;
    std::string latestTag;
    std::string releaseUrl;
    std::string exeAssetUrl;
    std::string exeAssetName;
    std::string downloadedPath;
};

struct WorkerArgs
{
    AsyncOpType op;
    std::string proxy;
    std::string token;
    std::string guildId;
    std::string channelId;
    std::string messageId;
    std::string query;
    std::string path;
    std::string body;
    bool selectNewest;
    bool notifyOnNew;
    std::string focusMessageId;
    std::string exeAssetUrl;
    std::string exeAssetName;
};

struct DetectedOsInfo
{
    DWORD major;
    DWORD minor;
    DWORD build;
    bool getVersionExOk;
    bool isWm5OrLater;
    std::string friendlyName;
    std::string platformType;
};

enum ControlId
{
    ID_PROXY_LABEL = 100,
    ID_PROXY,
    ID_TOKEN_LABEL,
    ID_TOKEN,
    ID_IMPORT_TOKEN,
    ID_LOGIN,
    ID_STATUS,
    ID_GUILDS,
    ID_CHANNELS,
    ID_MESSAGES,
    ID_MESSAGE,
    ID_OLDER,
    ID_NEWER,
    ID_REFRESH,
    ID_TYPING,
    ID_SEND,
    ID_REPLY,
    ID_PING,
    ID_EDIT,
    ID_DELETE,
    ID_LOGOUT,
    ID_SOFT_LEFT = 301,
    ID_SOFT_RIGHT = 302,
    ID_HK_LEFT_F1 = 311,
    ID_HK_RIGHT_F2 = 312,
    ID_MENU_PREFS = 401,
    ID_MENU_ABOUT = 402,
    ID_MENU_REFRESH = 403,
    ID_MENU_NEWER = 404,
    ID_MENU_TYPING = 405,
    ID_MENU_PING = 406,
    ID_MENU_LOGOUT = 407,
    ID_MENU_JUMP_REPLY = 408,
    ID_MENU_ATTACHMENTS = 409,
    ID_MENU_CHECK_UPDATE = 410,
    ID_MENU_INSERT_MENTION = 411,
    ID_MENU_TOGGLE_MARKDOWN = 412,
    ID_MENU_OLDER = 413,
    ID_MENU_MSG_ACTIONS = 414,
    ID_MENU_CHECK_NEW = 415,
    ID_MSG_ACT_REPLY = 420,
    ID_MSG_ACT_EDIT = 421,
    ID_MSG_ACT_DELETE = 422,
    ID_MSG_ACT_COPY = 423,
    ID_MSG_ACT_MENTION = 424,
    ID_MSG_ACT_URL = 425
};

static const TCHAR* WindowClassName = TEXT("DiscofiNativeWindow");
static const char* DefaultTlspProxy = "http://127.0.0.1:80";
static const unsigned __int64 PERM_SEND_MESSAGES = 0x0000000000000800ui64;

static HINSTANCE AppInstance;
static HWND MainWindow;
static HWND MenuBarHwnd = 0;
static HWND ProxyLabel;
static HWND ProxyEdit;
static HWND TokenLabel;
static HWND TokenEdit;
static HWND ImportTokenButton;
static HWND LoginButton;
static HWND StatusText;
static HWND GuildList;
static HWND ChannelList;
static HWND MessageList;
static HWND MessageEdit;
static HWND OlderButton;
static HWND NewerButton;
static HWND RefreshButton;
static HWND TypingButton;
static HWND SendButton;
static HWND ReplyButton;
static HWND PingButton;
static HWND EditButton;
static HWND DeleteButton;
static HWND LogoutButton;

static HBRUSH WindowBrush = 0;
static HBRUSH FaceBrush = 0;
static HFONT UiFont = 0;
static HFONT UiBoldFont = 0;

static WNDPROC OrigProxyEditProc = 0;
static WNDPROC OrigTokenEditProc = 0;
static WNDPROC OrigMessageEditProc = 0;
static WNDPROC OrigButtonProc = 0;
static WNDPROC OrigGuildListProc = 0;
static WNDPROC OrigChannelListProc = 0;
static WNDPROC OrigMessageListProc = 0;

static bool UpdatingLists = false;
static bool InChatView = false;
static bool MenuOpen = false;
static bool QuittingPrompt = false;

static int ThemeMode = THEME_DARK;
static bool SendReplyPing = true;
static bool Use12hTime = false;
static bool UseMarkdown = true;
static bool NotifySoundEnabled = true;
static int MessageLoadCount = 12;
static bool AutoSendTyping = true;
static bool CheckUpdateBeforeLogin = false;
static bool PendingLoginAfterUpdateCheck = false;
static int DmPollIntervalMinutes = 30;
static std::string LastSeenDmMessageId;

static DWORD LastTypingTick = 0;
static bool NetBusy = false;
static bool RefreshAfterWrite = false;
static int HistoryPageOffset = 0;
static std::string LastSeenMessageId;
static std::string CurrentToken;
static std::string CurrentProxy = DefaultTlspProxy;
static std::string CurrentUserId;
static std::string LoggedInUsername;
static std::vector<Guild> Guilds;
static std::vector<Channel> Channels;
static std::vector<Message> Messages;
static std::vector<int> RowToMessageIndex;
static int SelectedGuild = 0;
static int SelectedChannel = -1;
static int SelectedMessageIdx = -1;
static int LastWrappedWidth = 0;

static void Layout(HWND window);
static void StartLoadGuilds();
static void StartLoadChannels(int guildIndex);
static void StartLoadMessages(const std::string& paginationType,
                              const std::string& anchorId, bool selectNewest,
                              const std::string& focusMessageId = "",
                              bool notifyOnNew = false);
static void StartCheckGitHubUpdates(bool continueLoginAfter = false);
static void StartDownloadReleaseExe(const std::string& assetUrl,
                                     const std::string& assetName);
static void StartSearchMembersForMention(const std::string& query);
static void ImportTokenFromFile();
static void Login();
static void ContinueLogin();
static void StartSendChatMessage(bool asReply);
static void StartEditMessage();
static void StartDeleteMessage();
static void JumpToSelectedReply();
static void ShowSelectedMessageAttachments();
static void ShowSelectedMessageActionMenu();
static void CopySelectedMessageToBox();
static void MentionSelectedMessageAuthor();
static void ShowSelectedMessageUrls();
static void TriggerMessageNotification(const Message& msg);
static void ShowMentionPickerDialog();
static void InsertTextAtMessageCaret(const std::string& textToInsert);
static void SendTypingIndicator();
static void ToggleReplyPing();
static void ToggleMarkdown();
static void ShowPreferences();
static void ShowAbout();
static void Logout();
static void PromptQuit();
static void UpdateSoftkeys();
static void ForceFullScreenRedraw();
static void RefreshActionButtonFocusVisuals();
static void CycleFocus(BOOL previous);
static void OnLeftSoftkey();
static void OnRightSoftkey();
static bool InterceptSoftkey(WPARAM key);
static bool RunCommandId(int cmdId);
static bool HandleSmartphoneKeyDown(WPARAM key);
static void UnregisterSoftkeyHotkeys(HWND window);
static void SetSoftkeyOverrides(HWND window, bool enabled);
static void SetupSmartphoneSoftkeys(HWND window);
static void CleanupSmartphoneSoftkeys(HWND window);
static void CloseActiveMenu();
static void PopulateMessageList(bool selectNewest,
                                const std::string& focusMessageId = "");
static void UpdateSendControlsForSelectedChannel();
static void PersistCurrentSettings();
static void OnChannelSelectionChanged();

static TString Utf8ToWide(const std::string& input);
static std::string WideToUtf8(const TString& input);
static std::string BuildMessageListLine(const Message& msg);
static bool IsWm5OrLater();
static int GetDefaultDmPollIntervalMinutes();
static bool GetDefaultCheckUpdateBeforeLogin();
static void ResetDmCheckTimer();
static void StartCheckNewDmsBackground();
static std::string ReplaceCommonUtf8EmojisWithAscii(const std::string& input);
static std::string PrepareEmojiForDevice(const std::string& rawText);
static std::string JsonString(const JsonValue& object, const char* field,
                              const std::string& fallback);
static int JsonInt(const JsonValue& object, const char* field, int fallback);
static std::string BuildDmChannelName(const JsonValue& item);

static DetectedOsInfo DetectDeviceOsInfo()
{
    DetectedOsInfo info;
    info.major = 0;
    info.minor = 0;
    info.build = 0;
    info.getVersionExOk = false;
    info.isWm5OrLater = false;
    info.friendlyName = "Smartphone 2002 / WM2003 / CE <= 4.21";
    info.platformType = "Unknown";

#if defined(_WIN32_WCE)
    TCHAR platBuf[64];
    ZeroMemory(platBuf, sizeof(platBuf));
    if (SystemParametersInfo(SPI_GETPLATFORMTYPE, sizeof(platBuf) / sizeof(TCHAR),
                             platBuf, 0))
    {
        try
        {
            std::string pStr = WideToUtf8(TString(platBuf));
            if (!pStr.empty())
                info.platformType = pStr;
        }
        catch (const std::string&) {}
    }
#endif

    OSVERSIONINFO osvi;
    ZeroMemory(&osvi, sizeof(osvi));
    osvi.dwOSVersionInfoSize = sizeof(osvi);
    if (GetVersionEx(&osvi))
    {
        info.getVersionExOk = true;
        info.major = osvi.dwMajorVersion;
        info.minor = osvi.dwMinorVersion;
        info.build = LOWORD(osvi.dwBuildNumber);

        if (info.major == 3)
        {
            info.friendlyName = "Smartphone 2002 / Pocket PC 2002 (CE 3.0)";
            info.isWm5OrLater = false;
        }
        else if (info.major == 4 && info.minor == 21)
        {
            info.friendlyName = "Windows Mobile 2003 / 2003SE (CE 4.21)";
            info.isWm5OrLater = false;
        }
        else if (info.major == 4)
        {
            info.friendlyName = "Windows CE 4.x";
            info.isWm5OrLater = false;
        }
        else if (info.major < 4 || (info.major == 5 && info.minor == 0))
        {
            info.friendlyName = "Legacy Windows CE";
            info.isWm5OrLater = false;
        }
        else if (info.major == 5 && info.minor == 1)
        {
            info.friendlyName = "Windows Mobile 5.0 (CE 5.1)";
            info.isWm5OrLater = true;
        }
        else if (info.major == 5 && info.minor == 2)
        {
            info.friendlyName = "Windows Mobile 6 / 6.1 / 6.5 (CE 5.2)";
            info.isWm5OrLater = true;
        }
        else if (info.major >= 5)
        {
            info.friendlyName = "Windows Mobile / CE 5+";
            info.isWm5OrLater = true;
        }
    }

    return info;
}

static bool IsWm5OrLater()
{
    return DetectDeviceOsInfo().isWm5OrLater;
}

static int GetDefaultDmPollIntervalMinutes()
{
    return IsWm5OrLater() ? 10 : 30;
}

static bool GetDefaultCheckUpdateBeforeLogin()
{
    return IsWm5OrLater();
}

static COLORREF GetBgColor()
{
    if (ThemeMode == THEME_BLACK) return RGB(0, 0, 0);
    if (ThemeMode == THEME_DARK) return RGB(30, 31, 34);
    return GetSysColor(COLOR_WINDOW);
}

static COLORREF GetSurfaceColor()
{
    if (ThemeMode == THEME_BLACK) return RGB(12, 12, 14);
    if (ThemeMode == THEME_DARK) return RGB(43, 45, 49);
    return GetSysColor(COLOR_BTNFACE);
}

static COLORREF GetFgColor()
{
    if (ThemeMode == THEME_BLACK) return RGB(255, 255, 255);
    if (ThemeMode == THEME_DARK) return RGB(242, 243, 245);
    return GetSysColor(COLOR_WINDOWTEXT);
}

static COLORREF EnsureContrastingFg(COLORREF fg, COLORREF bg)
{
    if (fg == bg)
        return (bg == RGB(0, 0, 0)) ? RGB(255, 255, 255) : RGB(0, 0, 0);
    return fg;
}

static COLORREF GetFocusedButtonBgColor()
{
    if (ThemeMode == THEME_BLACK) return RGB(45, 92, 175);
    if (ThemeMode == THEME_DARK)  return RGB(68, 112, 205);
    return GetSysColor(COLOR_HIGHLIGHT);
}

static COLORREF GetFocusedButtonBorderColor()
{
    if (ThemeMode == THEME_BLACK) return RGB(180, 215, 255);
    if (ThemeMode == THEME_DARK)  return RGB(175, 205, 255);
    return RGB(0, 0, 0);
}

static void RecreateUiResources()
{
    if (WindowBrush != 0) { DeleteObject(WindowBrush); WindowBrush = 0; }
    if (FaceBrush != 0) { DeleteObject(FaceBrush); FaceBrush = 0; }
    WindowBrush = CreateSolidBrush(GetBgColor());
    FaceBrush = CreateSolidBrush(GetSurfaceColor());

    if (UiFont == 0 || UiBoldFont == 0)
    {
        HFONT baseFont = (HFONT)GetStockObject(SYSTEM_FONT);
        LOGFONT lf;
        ZeroMemory(&lf, sizeof(lf));
        GetObject(baseFont, sizeof(lf), &lf);
        if (UiFont == 0)
        {
            lf.lfWeight = FW_NORMAL;
            UiFont = CreateFontIndirect(&lf);
        }
        if (UiBoldFont == 0)
        {
            lf.lfWeight = FW_BOLD;
            UiBoldFont = CreateFontIndirect(&lf);
        }
    }
}

static void DestroyUiResources()
{
    if (WindowBrush != 0) { DeleteObject(WindowBrush); WindowBrush = 0; }
    if (FaceBrush != 0) { DeleteObject(FaceBrush); FaceBrush = 0; }
    if (UiFont != 0) { DeleteObject(UiFont); UiFont = 0; }
    if (UiBoldFont != 0) { DeleteObject(UiBoldFont); UiBoldFont = 0; }
}

static void ApplyFontsToControls()
{
    HWND allControls[] = {
        ProxyLabel, ProxyEdit, TokenLabel, TokenEdit, ImportTokenButton,
        LoginButton, StatusText, GuildList, ChannelList, MessageList,
        MessageEdit, OlderButton, NewerButton, RefreshButton, TypingButton,
        SendButton, ReplyButton, PingButton, EditButton, DeleteButton, LogoutButton
    };
    int count = sizeof(allControls) / sizeof(allControls[0]);
    for (int i = 0; i < count; ++i)
    {
        if (allControls[i] != 0)
        {
            HFONT f = (allControls[i] == ProxyLabel || allControls[i] == TokenLabel ||
                       allControls[i] == StatusText) ? UiBoldFont : UiFont;
            if (f != 0)
                SendMessage(allControls[i], WM_SETFONT, (WPARAM)f, FALSE);
        }
    }
}

static void EnsureTaskbarVisible(HWND window)
{
    if (window != 0)
        SHFullScreen(window, SHFS_SHOWTASKBAR);
}

static TString Utf8ToWide(const std::string& input)
{
    if (input.empty()) return TString();
    int count = MultiByteToWideChar(CP_UTF8, 0, input.c_str(),
                                    (int)input.size(), 0, 0);
    if (count <= 0)
    {
        count = MultiByteToWideChar(CP_ACP, 0, input.c_str(),
                                    (int)input.size(), 0, 0);
        if (count <= 0) throw std::string("Could not decode text.");
        TString fallback(count, TEXT('\0'));
        MultiByteToWideChar(CP_ACP, 0, input.c_str(), (int)input.size(),
                            &fallback[0], count);
        return fallback;
    }
    TString output(count, TEXT('\0'));
    if (MultiByteToWideChar(CP_UTF8, 0, input.c_str(), (int)input.size(),
                            &output[0], count) != count)
        throw std::string("Could not decode UTF-8 text.");
    return output;
}

static std::string WideToUtf8(const TString& input)
{
    if (input.empty()) return std::string();
    int count = WideCharToMultiByte(CP_UTF8, 0, input.c_str(),
                                    (int)input.size(), 0, 0, 0, 0);
    if (count <= 0) throw std::string("Could not encode UTF-8 text.");
    std::string output(count, '\0');
    if (WideCharToMultiByte(CP_UTF8, 0, input.c_str(), (int)input.size(),
                            &output[0], count, 0, 0) != count)
        throw std::string("Could not encode UTF-8 text.");
    return output;
}

static TString GetAppFolderFile(const char* name)
{
    TCHAR path[MAX_PATH];
    DWORD length = GetModuleFileName(0, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
        throw std::string("Could not locate the application folder.");
    TCHAR* slash = _tcsrchr(path, TEXT('\\'));
    if (slash == 0) throw std::string("Could not locate the application folder.");
    slash[1] = 0;

    size_t nameLen = strlen(name);
    size_t pathLen = _tcslen(path);
    if (pathLen + nameLen + 1 > MAX_PATH)
        throw std::string("File path is too long.");

    TCHAR full[MAX_PATH];
    _tcscpy(full, path);
    size_t i = 0;
    for (i = 0; i < nameLen; ++i)
        full[pathLen + i] = (TCHAR)name[i];
    full[pathLen + nameLen] = 0;
    return TString(full);
}

static std::string TrimAndCapToken(const std::string& raw)
{
    std::string data = raw;
    if (data.size() >= 3 &&
        (unsigned char)data[0] == 0xEF &&
        (unsigned char)data[1] == 0xBB &&
        (unsigned char)data[2] == 0xBF)
    {
        data.erase(0, 3);
    }

    size_t start = 0;
    while (start < data.size() &&
           (data[start] == ' ' || data[start] == '\t' ||
            data[start] == '\r' || data[start] == '\n'))
        ++start;
    size_t end = data.size();
    while (end > start &&
           (data[end - 1] == ' ' || data[end - 1] == '\t' ||
            data[end - 1] == '\r' || data[end - 1] == '\n'))
        --end;

    std::string trimmed = data.substr(start, end - start);
    if (trimmed.size() >= 2 &&
        ((trimmed[0] == '"' && trimmed[trimmed.size() - 1] == '"') ||
         (trimmed[0] == '\'' && trimmed[trimmed.size() - 1] == '\'')))
    {
        trimmed = trimmed.substr(1, trimmed.size() - 2);
    }

    if (trimmed.size() > 200) trimmed.resize(200);
    return trimmed;
}

static std::string TrimProxyUrl(const std::string& raw)
{
    size_t start = 0;
    while (start < raw.size() &&
           (raw[start] == ' ' || raw[start] == '\t' ||
            raw[start] == '\r' || raw[start] == '\n'))
        ++start;
    size_t end = raw.size();
    while (end > start &&
           (raw[end - 1] == ' ' || raw[end - 1] == '\t' ||
            raw[end - 1] == '\r' || raw[end - 1] == '\n' ||
            raw[end - 1] == '/'))
        --end;
    return raw.substr(start, end - start);
}

static std::string ResolveEffectiveProxy()
{
    std::string p = TrimProxyUrl(CurrentProxy);
    if (p.empty())
        p = TrimProxyUrl(Storage::LoadProxy());
    if (p.empty())
        p = DefaultTlspProxy;
    return p;
}

static unsigned __int64 ParseUint64Dec(const std::string& str)
{
    unsigned __int64 value = 0;
    size_t i = 0;
    for (i = 0; i < str.size(); ++i)
    {
        char c = str[i];
        if (c < '0' || c > '9') return 0;
        value = value * 10 + (unsigned __int64)(c - '0');
    }
    return value;
}

static unsigned __int64 ParseSnowflake(const std::string& idStr)
{
    return ParseUint64Dec(idStr);
}

static std::string FormatSnowflakeTime(const std::string& idStr)
{
    unsigned __int64 sf = ParseSnowflake(idStr);
    if (sf == 0) return "";
    unsigned __int64 ms = (sf >> 22) + 1420070400000ui64;
    unsigned __int64 sec = ms / 1000ui64;
    unsigned __int64 ft100ns = (sec + 11644473600ui64) * 10000000ui64;

    FILETIME ft, localFt;
    ft.dwLowDateTime = (DWORD)(ft100ns & 0xFFFFFFFFui64);
    ft.dwHighDateTime = (DWORD)(ft100ns >> 32);
    if (!FileTimeToLocalFileTime(&ft, &localFt)) return "";

    SYSTEMTIME st;
    if (!FileTimeToSystemTime(&localFt, &st)) return "";

    char buf[20];
    if (Use12hTime)
    {
        int hour12 = (int)st.wHour % 12;
        if (hour12 == 0) hour12 = 12;
        const char* ampm = (st.wHour >= 12) ? "PM" : "AM";
        sprintf(buf, "%d:%02u %s", hour12, (unsigned int)st.wMinute, ampm);
    }
    else
    {
        sprintf(buf, "%02u:%02u", (unsigned int)st.wHour, (unsigned int)st.wMinute);
    }
    return std::string(buf);
}

static bool HasValidTokenPrefix(const std::string& token)
{
    size_t dot = token.find('.');
    if (dot == std::string::npos || dot < 4) return false;
    size_t i = 0;
    for (i = 0; i < dot; ++i)
    {
        unsigned char c = (unsigned char)token[i];
        if (c <= ' ') return false;
    }
    return true;
}

static TString ReadControl(HWND control)
{
    if (control == 0) return TString();
    int length = GetWindowTextLength(control);
    if (length <= 0) return TString();
    TString value(length + 1, TEXT('\0'));
    GetWindowText(control, &value[0], length + 1);
    value.resize(length);
    return value;
}

static std::string ReadControlUtf8(HWND control)
{
    return WideToUtf8(ReadControl(control));
}

static HWND AddControl(const TCHAR* type, const TCHAR* text, DWORD style,
                       int id, HWND parent)
{
    return CreateWindow(type, text, WS_CHILD | WS_VISIBLE | style,
                        0, 0, 10, 10, parent, (HMENU)id,
                        AppInstance, 0);
}

static void SetStatus(const std::string& value)
{
    if (StatusText != 0 && IsWindow(StatusText))
    {
        try
        {
            TString wide(Utf8ToWide(value));
            SetWindowText(StatusText, wide.c_str());
            RedrawWindow(StatusText, 0, 0,
                         RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
        }
        catch (const std::string&) {}
    }
}

static void UpdateDefaultStatusLine()
{
    std::string status = !LoggedInUsername.empty() ? LoggedInUsername : "Ready";
    if (HistoryPageOffset > 0)
    {
        char pageBuf[32];
        sprintf(pageBuf, " (Older p.%d)", HistoryPageOffset);
        status += pageBuf;
    }
    SetStatus(status);
}

static void RefreshActionButtonFocusVisuals()
{
    HWND btns[] = {
        ImportTokenButton, LoginButton, SendButton,
        ReplyButton, EditButton, DeleteButton
    };
    int count = sizeof(btns) / sizeof(btns[0]);
    for (int i = 0; i < count; ++i)
    {
        if (btns[i] != 0 && IsWindow(btns[i]))
            InvalidateRect(btns[i], 0, TRUE);
    }
}

static void DrawActionButton(const DRAWITEMSTRUCT* dis)
{
    if (dis == 0 || dis->hwndItem == 0) return;

    HWND focused = GetFocus();
    bool hasFocus = (focused == dis->hwndItem) ||
                    ((dis->itemState & ODS_FOCUS) != 0);
    bool pressed = ((dis->itemState & ODS_SELECTED) != 0);

    COLORREF bg = hasFocus ? GetFocusedButtonBgColor() : GetSurfaceColor();
    COLORREF fg = hasFocus
        ? RGB(255, 255, 255)
        : EnsureContrastingFg(
            (ThemeMode == THEME_SYSTEM) ? GetSysColor(COLOR_BTNTEXT) : GetFgColor(),
            bg);
    COLORREF border = hasFocus
        ? GetFocusedButtonBorderColor()
        : ((ThemeMode == THEME_SYSTEM) ? GetSysColor(COLOR_BTNSHADOW) : RGB(100, 105, 115));

    if (pressed)
    {
        bg = RGB(30, 65, 130);
        fg = RGB(255, 255, 255);
        border = RGB(255, 255, 255);
    }

    HBRUSH hbr = CreateSolidBrush(bg);
    FillRect(dis->hDC, &dis->rcItem, hbr);
    DeleteObject(hbr);

    HPEN pen = CreatePen(PS_SOLID, hasFocus ? 2 : 1, border);
    HPEN oldPen = (HPEN)SelectObject(dis->hDC, pen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(dis->hDC, GetStockObject(NULL_BRUSH));
    Rectangle(dis->hDC, dis->rcItem.left, dis->rcItem.top,
              dis->rcItem.right, dis->rcItem.bottom);
    SelectObject(dis->hDC, oldBrush);
    SelectObject(dis->hDC, oldPen);
    DeleteObject(pen);

    TCHAR label[64];
    label[0] = 0;
    GetWindowText(dis->hwndItem, label, 64);

    TString textToDraw;
    if (hasFocus && label[0] != 0)
        textToDraw = TString(TEXT(">")) + label;
    else
        textToDraw = label;

    SetBkMode(dis->hDC, TRANSPARENT);
    SetTextColor(dis->hDC, fg);
    HFONT prevFont = (HFONT)SelectObject(
        dis->hDC,
        hasFocus
            ? (UiBoldFont ? UiBoldFont : (HFONT)GetStockObject(SYSTEM_FONT))
            : (UiFont ? UiFont : (HFONT)GetStockObject(SYSTEM_FONT)));

    RECT rcText = dis->rcItem;
    InflateRect(&rcText, -1, 0);
    DrawText(dis->hDC, textToDraw.c_str(), (int)textToDraw.size(), &rcText,
             DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    SelectObject(dis->hDC, prevFont);
}

// ---------------------------------------------------------------------------
// 100% Smartphone 2002 (CE 3.0) compatible multi-row ListBox word-wrapper.
// Uses only standard single-height LISTBOX items + GetTextExtentPoint32.
// ---------------------------------------------------------------------------
static int GetMessageListInnerWidth(HWND listHwnd)
{
    int availW = 148;
    if (listHwnd != 0 && IsWindow(listHwnd))
    {
        RECT rcClient;
        GetClientRect(listHwnd, &rcClient);
        int w = (rcClient.right - rcClient.left) -
                GetSystemMetrics(SM_CXVSCROLL) - 6;
        if (w >= 40) availW = w;
    }
    return availW;
}

static void SplitWideTextIntoWrappedRows(HDC hdc, const TString& text,
                                         int maxPixelWidth,
                                         std::vector<TString>& outRows)
{
    outRows.clear();
    if (text.empty())
    {
        outRows.push_back(TString());
        return;
    }

    size_t pos = 0;
    size_t len = text.size();
    bool firstRow = true;

    while (pos < len)
    {
        size_t nl = text.find(TEXT('\n'), pos);
        size_t segEnd = (nl == TString::npos) ? len : nl;
        size_t cur = pos;

        if (cur == segEnd)
        {
            outRows.push_back(TString());
            firstRow = false;
        }

        while (cur < segEnd)
        {
            while (cur < segEnd && text[cur] == TEXT(' ') && cur > pos)
                ++cur;
            if (cur >= segEnd) break;

            TString prefix = firstRow ? TString() : TString(TEXT("  "));
            int rem = (int)(segEnd - cur);
            int fit = 1;
            int low = 1;
            int high = rem;

            while (low <= high)
            {
                int mid = low + (high - low) / 2;
                TString candidate = prefix;
                candidate.append(text, cur, (size_t)mid);
                SIZE sz;
                sz.cx = 0;
                sz.cy = 0;
                if (hdc != 0 &&
                    GetTextExtentPoint32(hdc, candidate.c_str(),
                                         (int)candidate.size(), &sz))
                {
                    if (sz.cx <= maxPixelWidth)
                    {
                        fit = mid;
                        low = mid + 1;
                    }
                    else
                    {
                        high = mid - 1;
                    }
                }
                else
                {
                    fit = mid;
                    break;
                }
            }

            if (fit < 1) fit = 1;
            if (fit > rem) fit = rem;

            size_t breakEnd = cur + (size_t)fit;
            if (breakEnd < segEnd)
            {
                size_t sp = breakEnd;
                while (sp > cur && text[sp - 1] != TEXT(' '))
                    --sp;
                if (sp > cur)
                    breakEnd = sp;
            }

            size_t trimEnd = breakEnd;
            while (trimEnd > cur && text[trimEnd - 1] == TEXT(' '))
                --trimEnd;

            TString rowStr = prefix;
            rowStr.append(text, cur, trimEnd - cur);
            outRows.push_back(rowStr);

            firstRow = false;
            cur = breakEnd;
        }

        if (nl == TString::npos) break;
        pos = nl + 1;
    }

    if (outRows.empty())
        outRows.push_back(TString());
}

static int FindFirstRowForMessage(int msgIdx)
{
    size_t i = 0;
    for (i = 0; i < RowToMessageIndex.size(); ++i)
    {
        if (RowToMessageIndex[i] == msgIdx)
            return (int)i;
    }
    return -1;
}

static int FindLastRowForMessage(int msgIdx)
{
    int found = -1;
    size_t i = 0;
    for (i = 0; i < RowToMessageIndex.size(); ++i)
    {
        if (RowToMessageIndex[i] == msgIdx)
            found = (int)i;
    }
    return found;
}

static int ShowSystemDialog(const TCHAR* text, const TCHAR* caption, UINT type)
{
    CloseActiveMenu();
    SetSoftkeyOverrides(MainWindow, false);
    int result = MessageBox(MainWindow, text, caption, type);
    if (IsWindow(MainWindow))
    {
        SetSoftkeyOverrides(MainWindow, true);
        ForceFullScreenRedraw();
    }
    return result;
}

static void PlayAlertSound()
{
    if (!NotifySoundEnabled) return;
    MessageBeep(MB_ICONASTERISK);
}

static std::string FormatNotificationText(const Message& msg)
{
    std::string locLabel = "in chat";
    if (SelectedChannel >= 0 && (size_t)SelectedChannel < Channels.size())
    {
        const Channel& ch = Channels[SelectedChannel];
        if (ch.isDm)
        {
            locLabel = "in DM";
        }
        else if (SelectedGuild >= 0 && (size_t)SelectedGuild < Guilds.size())
        {
            locLabel = "in #" + ch.name + " (" + Guilds[SelectedGuild].name + ")";
        }
        else
        {
            locLabel = "in #" + ch.name;
        }
    }

    std::string snippet = PrepareEmojiForDevice(msg.content);
    if (snippet.empty() && !msg.attachments.empty())
        snippet = "[Attachment: " + msg.attachments[0].filename + "]";
    if (snippet.size() > 90)
        snippet = snippet.substr(0, 87) + "...";

    return msg.author + " " + locLabel + ": \"" + snippet + "\"";
}

static void TriggerMessageNotification(const Message& msg)
{
    PlayAlertSound();
    std::string text = FormatNotificationText(msg);
    SetStatus(text);
    try
    {
        std::string fullDialog = text + "\r\n\r\nJump to latest messages?";
        TString wideDialog = Utf8ToWide(fullDialog);
        if (ShowSystemDialog(wideDialog.c_str(), TEXT("New Message"),
                             MB_YESNO | MB_ICONINFORMATION) == IDYES)
        {
            HistoryPageOffset = 0;
            StartLoadMessages("", "", true);
        }
    }
    catch (const std::string&) {}
}

static void ResetDmCheckTimer()
{
    if (MainWindow == 0 || !IsWindow(MainWindow)) return;
    KillTimer(MainWindow, ID_TIMER_DM_CHECK);
    int mins = (DmPollIntervalMinutes == 10) ? 10 : 30;
    DWORD intervalMs = (DWORD)mins * 60UL * 1000UL;
    SetTimer(MainWindow, ID_TIMER_DM_CHECK, intervalMs, 0);
}

struct DmCheckArgs
{
    std::string proxy;
    std::string token;
    std::string currentUserId;
    std::string previousLatestDmId;
};

struct DmCheckResult
{
    bool ok;
    bool hasNewDm;
    std::string latestDmId;
    std::string authorName;
    std::string channelName;
    std::string preview;
};

static DWORD WINAPI DmCheckWorkerProc(LPVOID param)
{
    DmCheckArgs* args = (DmCheckArgs*)param;
    DmCheckResult* res = new DmCheckResult();
    res->ok = false;
    res->hasNewDm = false;

    try
    {
        DiscordApi api(args->proxy, args->token);
        JsonValue dmChannels = api.Get("/users/@me/channels");

        std::string newestMsgId;
        std::string newestChannelId;
        std::string newestChannelName = "DM";

        int i = 0;
        for (i = 0; i < dmChannels.Count(); ++i)
        {
            const JsonValue& ch = dmChannels.At(i);
            std::string lastId = JsonString(ch, "last_message_id", "");
            if (lastId.empty()) continue;
            if (newestMsgId.empty() ||
                ParseSnowflake(lastId) > ParseSnowflake(newestMsgId))
            {
                newestMsgId = lastId;
                newestChannelId = JsonString(ch, "id", "");
                newestChannelName = BuildDmChannelName(ch);
            }
        }

        res->latestDmId = newestMsgId;
        res->ok = true;

        if (!newestMsgId.empty() && !newestChannelId.empty() &&
            newestMsgId != args->previousLatestDmId)
        {
            JsonValue msgs = api.Get(
                std::string("/channels/") + newestChannelId + "/messages?limit=1");
            if (msgs.Count() > 0)
            {
                const JsonValue& m = msgs.At(0);
                const JsonValue& author = m.Get("author");
                std::string authorId = JsonString(author, "id", "");
                std::string authorName = JsonString(author, "global_name", "");
                if (authorName.empty())
                    authorName = JsonString(author, "username", "User");

                if (args->currentUserId.empty() || authorId != args->currentUserId)
                {
                    res->hasNewDm = true;
                    res->authorName = authorName;
                    res->channelName = newestChannelName;
                    res->preview = JsonString(m, "content", "");
                }
            }
        }
    }
    catch (...)
    {
        res->ok = false;
    }

    delete args;
    if (MainWindow != 0 && IsWindow(MainWindow))
        PostMessage(MainWindow, WM_DM_CHECK_DONE, 0, (LPARAM)res);
    else
        delete res;
    return 0;
}

static void StartCheckNewDmsBackground()
{
    if (CurrentToken.empty() || NetBusy) return;

    DmCheckArgs* args = new DmCheckArgs();
    args->proxy = ResolveEffectiveProxy();
    args->token = CurrentToken;
    args->currentUserId = CurrentUserId;
    args->previousLatestDmId = LastSeenDmMessageId;

    HANDLE hThread = CreateThread(0, 0, DmCheckWorkerProc, args, 0, 0);
    if (hThread == 0)
        delete args;
    else
        CloseHandle(hThread);
}

static void HandleDmCheckDone(DmCheckResult* res)
{
    if (res == 0) return;
    if (res->ok && !res->latestDmId.empty())
    {
        bool firstBaseline = LastSeenDmMessageId.empty();
        LastSeenDmMessageId = res->latestDmId;

        if (!firstBaseline && res->hasNewDm)
        {
            PlayAlertSound();
            std::string snip = PrepareEmojiForDevice(res->preview);
            if (snip.size() > 60)
                snip = snip.substr(0, 57) + "...";
            std::string note = "New DM from " + res->authorName +
                               " (" + res->channelName + ")";
            if (!snip.empty())
                note += ": " + snip;
            SetStatus(note);
        }
    }
    delete res;
}

static std::string ToLowerAscii(const std::string& s)
{
    std::string out = s;
    size_t i = 0;
    for (i = 0; i < out.size(); ++i)
    {
        if (out[i] >= 'A' && out[i] <= 'Z')
            out[i] = (char)(out[i] - 'A' + 'a');
    }
    return out;
}

static bool EndsWithIgnoreCase(const std::string& s, const std::string& suffix)
{
    if (s.size() < suffix.size()) return false;
    std::string a = ToLowerAscii(s.substr(s.size() - suffix.size()));
    std::string b = ToLowerAscii(suffix);
    return a == b;
}

static std::string FormatByteSize(const std::string& rawSize)
{
    if (rawSize.empty()) return "";
    unsigned __int64 bytes = ParseUint64Dec(rawSize);
    if (bytes == 0 && rawSize != "0") return rawSize;

    char buf[48];
    if (bytes >= 1048576ui64)
    {
        unsigned __int64 whole = bytes / 1048576ui64;
        unsigned __int64 tenths = ((bytes % 1048576ui64) * 10ui64) / 1048576ui64;
        sprintf(buf, "%u.%u MB (%s B)",
                (unsigned int)whole, (unsigned int)tenths, rawSize.c_str());
    }
    else if (bytes >= 1024ui64)
    {
        unsigned __int64 kb = bytes / 1024ui64;
        sprintf(buf, "%u KB (%s B)", (unsigned int)kb, rawSize.c_str());
    }
    else
    {
        sprintf(buf, "%s B", rawSize.c_str());
    }
    return std::string(buf);
}

static const char* ClassifyAttachmentType(const std::string& filename)
{
    if (EndsWithIgnoreCase(filename, ".png") ||
        EndsWithIgnoreCase(filename, ".jpg") ||
        EndsWithIgnoreCase(filename, ".jpeg") ||
        EndsWithIgnoreCase(filename, ".gif") ||
        EndsWithIgnoreCase(filename, ".webp") ||
        EndsWithIgnoreCase(filename, ".bmp"))
    {
        return "[Image]";
    }
    if (EndsWithIgnoreCase(filename, ".mp4") ||
        EndsWithIgnoreCase(filename, ".mov") ||
        EndsWithIgnoreCase(filename, ".webm") ||
        EndsWithIgnoreCase(filename, ".mp3") ||
        EndsWithIgnoreCase(filename, ".ogg") ||
        EndsWithIgnoreCase(filename, ".wav"))
    {
        return "[Media]";
    }
    return "[File]";
}

static std::string SanitizeExeFilename(const std::string& rawName)
{
    std::string name = rawName;
    size_t slashPos = name.find_last_of("/\\");
    if (slashPos != std::string::npos)
        name = name.substr(slashPos + 1);

    std::string cleaned;
    size_t i = 0;
    for (i = 0; i < name.size(); ++i)
    {
        unsigned char c = (unsigned char)name[i];
        if (c < 32 || c == ':' || c == '*' || c == '?' ||
            c == '"' || c == '<' || c == '>' || c == '|')
            cleaned += '_';
        else
            cleaned += (char)c;
    }

    if (cleaned.empty())
        cleaned = "Discofi.exe";
    else if (!EndsWithIgnoreCase(cleaned, ".exe"))
        cleaned += ".exe";
    return cleaned;
}

static bool IsReadOnlyChannelName(const std::string& name)
{
    std::string low = ToLowerAscii(name);
    if (low.find("rule") != std::string::npos) return true;
    if (low.find("announce") != std::string::npos) return true;
    if (low.find("read-only") != std::string::npos) return true;
    if (low.find("readonly") != std::string::npos) return true;
    if (low == "info" || low == "information" || low == "welcome") return true;
    return false;
}

static std::string JsonString(const JsonValue& object, const char* field,
                              const std::string& fallback)
{
    const JsonValue& value = object.Get(field);
    return value.GetType() == JsonValue::String ||
           value.GetType() == JsonValue::Number ? value.AsString() : fallback;
}

static int JsonInt(const JsonValue& object, const char* field, int fallback)
{
    std::string s = JsonString(object, field, "");
    if (s.empty()) return fallback;
    return atoi(s.c_str());
}

static void EvaluateChannelSendPermission(const JsonValue& item,
                                         const std::string& guildId,
                                         Channel& outChannel)
{
    outChannel.canSend = true;
    outChannel.lockReason = "";

    if (!outChannel.isDm && IsReadOnlyChannelName(outChannel.name))
    {
        outChannel.canSend = false;
        outChannel.lockReason = "Read-only / rules channel name.";
    }

    std::string permsStr = JsonString(item, "permissions", "");
    if (!permsStr.empty())
    {
        unsigned __int64 perms = ParseUint64Dec(permsStr);
        if ((perms & PERM_SEND_MESSAGES) == 0)
        {
            outChannel.canSend = false;
            outChannel.lockReason = "No Send Messages permission.";
            return;
        }
    }

    const JsonValue& overwrites = item.Get("permission_overwrites");
    if (overwrites.GetType() == JsonValue::Array)
    {
        int i = 0;
        for (i = 0; i < overwrites.Count(); ++i)
        {
            const JsonValue& ow = overwrites.At(i);
            std::string owId = JsonString(ow, "id", "");
            if (!guildId.empty() && owId == guildId)
            {
                std::string denyStr = JsonString(ow, "deny", "");
                unsigned __int64 denyBits = ParseUint64Dec(denyStr);
                if ((denyBits & PERM_SEND_MESSAGES) != 0)
                {
                    outChannel.canSend = false;
                    outChannel.lockReason = "Send Messages denied in channel.";
                    return;
                }
            }
        }
    }
}

static bool CanSendInCurrentChannel(std::string* outReason)
{
    if (SelectedChannel < 0 || (size_t)SelectedChannel >= Channels.size())
    {
        if (outReason) *outReason = "Select a channel first.";
        return false;
    }
    const Channel& ch = Channels[SelectedChannel];
    if (!ch.canSend)
    {
        if (outReason)
        {
            *outReason = ch.lockReason.empty()
                ? "Sending is blocked in this channel."
                : ch.lockReason;
        }
        return false;
    }
    return true;
}

static void UpdateSendControlsForSelectedChannel()
{
    bool allowed = false;
    if (SelectedChannel >= 0 && (size_t)SelectedChannel < Channels.size())
        allowed = Channels[SelectedChannel].canSend;

    if (SendButton != 0)
    {
        SetWindowText(SendButton, allowed ? TEXT("Send") : TEXT("Locked"));
        InvalidateRect(SendButton, 0, TRUE);
    }
    if (ReplyButton != 0)
    {
        SetWindowText(ReplyButton, allowed ? TEXT("Reply") : TEXT("Locked"));
        InvalidateRect(ReplyButton, 0, TRUE);
    }
    RefreshActionButtonFocusVisuals();
}

static std::string ResolveMentionTag(const std::string& rawTag,
                                     const Message& msg)
{
    if (rawTag.size() >= 4 && rawTag[0] == '<' && rawTag[1] == '@' &&
        rawTag[rawTag.size() - 1] == '>')
    {
        size_t idStart = 2;
        if (rawTag[2] == '!') idStart = 3;
        std::string uid = rawTag.substr(idStart, rawTag.size() - idStart - 1);
        size_t i = 0;
        for (i = 0; i < msg.mentions.size(); ++i)
        {
            if (msg.mentions[i].id == uid && !msg.mentions[i].displayName.empty())
                return "@" + msg.mentions[i].displayName;
        }
        return "@" + uid;
    }

    if (rawTag.size() >= 4 && rawTag[0] == '<' && rawTag[1] == '#' &&
        rawTag[rawTag.size() - 1] == '>')
    {
        std::string cid = rawTag.substr(2, rawTag.size() - 3);
        size_t i = 0;
        for (i = 0; i < Channels.size(); ++i)
        {
            if (Channels[i].id == cid && !Channels[i].name.empty())
                return "#" + Channels[i].name;
        }
        return "#" + cid;
    }

    return rawTag;
}

static std::string FormatDisplayBody(const Message& msg)
{
    std::string out;
    const std::string& src = msg.content;
    bool mono = false;
    bool lineStart = true;

    size_t i = 0;
    while (i < src.size())
    {
        char c = src[i];
        if (c == '\r') { ++i; continue; }
        if (c == '\n')
        {
            out += " ";
            lineStart = true;
            ++i;
            continue;
        }

        if (UseMarkdown && !mono)
        {
            if (lineStart && c == '#')
            {
                size_t p = i;
                while (p < src.size() && src[p] == '#') ++p;
                if (p - i <= 3 && p < src.size() && src[p] == ' ')
                {
                    i = p + 1;
                    lineStart = false;
                    continue;
                }
            }
            if (lineStart && c == '-' && i + 2 < src.size() &&
                src[i + 1] == '#' && src[i + 2] == ' ')
            {
                i += 3;
                lineStart = false;
                continue;
            }
            if (c == '*')
            {
                if (i + 1 < src.size() && src[i + 1] == '*')
                {
                    if (src.find("**", i + 2) != std::string::npos ||
                        out.find("**") != std::string::npos)
                    {
                        i += 2;
                        lineStart = false;
                        continue;
                    }
                }
                else if (src.find('*', i + 1) != std::string::npos)
                {
                    i += 1;
                    lineStart = false;
                    continue;
                }
            }
            if (c == '<' && i + 2 < src.size() &&
                (src[i + 1] == '@' || src[i + 1] == '#'))
            {
                size_t closePos = src.find('>', i + 2);
                if (closePos != std::string::npos && closePos - i < 32)
                {
                    out += ResolveMentionTag(src.substr(i, closePos - i + 1), msg);
                    i = closePos + 1;
                    lineStart = false;
                    continue;
                }
            }
        }

        if (UseMarkdown && c == '`')
        {
            if (mono || src.find('`', i + 1) != std::string::npos)
            {
                mono = !mono;
                ++i;
                lineStart = false;
                continue;
            }
        }

        out += c;
        lineStart = false;
        ++i;
    }

    if (!msg.attachments.empty())
    {
        char attBuf[28];
        sprintf(attBuf, " [Att:%u]", (unsigned int)msg.attachments.size());
        out += attBuf;
    }
    if (msg.edited)
        out += " (edited)";

    size_t e = 0;
    for (e = 0; e < msg.embeds.size(); ++e)
    {
        if (!msg.embeds[e].title.empty())
            out += " | " + msg.embeds[e].title;
        else if (!msg.embeds[e].description.empty())
            out += " | " + msg.embeds[e].description;
    }

    if (!msg.reactions.empty())
    {
        out += " [";
        size_t r = 0;
        for (r = 0; r < msg.reactions.size(); ++r)
        {
            if (r > 0) out += " ";
            char rxBuf[48];
            sprintf(rxBuf, "%s %d", msg.reactions[r].label.c_str(),
                    msg.reactions[r].count);
            out += rxBuf;
        }
        out += "]";
    }

    if (out.empty())
        out = "(no text)";
    return out;
}

static std::string ReplaceCommonUtf8EmojisWithAscii(const std::string& input)
{
    struct EmojiMap { const char* utf8; const char* ascii; };
    static const EmojiMap kMap[] = {
        { "\xF0\x9F\x98\x80", ":D" },   // 😀
        { "\xF0\x9F\x98\x81", ":D" },   // 😁
        { "\xF0\x9F\x98\x82", "LOL" },  // 😂
        { "\xF0\x9F\x98\x83", ":D" },   // 😃
        { "\xF0\x9F\x98\x84", ":D" },   // 😄
        { "\xF0\x9F\x98\x89", ";)" },   // 😉
        { "\xF0\x9F\x98\x8A", ":)" },   // 😊
        { "\xF0\x9F\x98\x8D", "<3" },   // 😍
        { "\xF0\x9F\x98\x92", ":/" },   // 😒
        { "\xF0\x9F\x98\x94", ":/" },   // 😔
        { "\xF0\x9F\x98\x98", ":*" },   // 😘
        { "\xF0\x9F\x98\x9B", ":P" },   // 😛
        { "\xF0\x9F\x98\x9C", ";P" },   // 😜
        { "\xF0\x9F\x98\xA2", ":'(" },  // 😢
        { "\xF0\x9F\x98\xAD", "T_T" },  // 😭
        { "\xF0\x9F\x98\xA0", ">:(" },  // 😠
        { "\xF0\x9F\x91\x8D", "(y)" },  // 👍
        { "\xF0\x9F\x91\x8E", "(n)" },  // 👎
        { "\xF0\x9F\x94\xA5", "[FIRE]" }, // 🔥
        { "\xE2\x9D\xA4\xEF\xB8\x8F", "<3" }, // ❤️
        { "\xE2\x9D\xA4", "<3" },       // ❤
        { "\xF0\x9F\x92\x94", "</3" },  // 💔
        { "\xE2\x9C\x85", "[OK]" },     // ✅
        { "\xE2\x9D\x8C", "[X]" }       // ❌
    };

    std::string out = input;
    size_t count = sizeof(kMap) / sizeof(kMap[0]);
    for (size_t i = 0; i < count; ++i)
    {
        std::string needle(kMap[i].utf8);
        size_t pos = 0;
        while ((pos = out.find(needle, pos)) != std::string::npos)
        {
            out.replace(pos, needle.size(), kMap[i].ascii);
            pos += strlen(kMap[i].ascii);
        }
    }
    return out;
}

static std::string PrepareEmojiForDevice(const std::string& rawText)
{
    if (IsWm5OrLater())
        return rawText;
    return ReplaceCommonUtf8EmojisWithAscii(rawText);
}

static std::string BuildMessageListLine(const Message& msg)
{
    std::string line = msg.author;
    std::string timeStr = FormatSnowflakeTime(msg.id);
    if (!timeStr.empty())
        line += " (" + timeStr + ")";
    if (!msg.replyToId.empty())
    {
        line += msg.replyAuthor.empty()
            ? " [Reply]"
            : (" [->" + msg.replyAuthor + "]");
    }
    line += ": " + FormatDisplayBody(msg);
    return line;
}

static std::string ExtractFirstUrlFromText(const std::string& text)
{
    size_t pos = text.find("https://");
    size_t httpPos = text.find("http://");
    if (pos == std::string::npos || (httpPos != std::string::npos && httpPos < pos))
        pos = httpPos;
    if (pos == std::string::npos) return "";

    size_t endPos = pos;
    while (endPos < text.size())
    {
        char c = text[endPos];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' ||
            c == '<' || c == '>' || c == '"' || c == '\'')
            break;
        ++endPos;
    }
    return text.substr(pos, endPos - pos);
}

static void OnLeftSoftkey()
{
    PromptQuit();
}

static void OnRightSoftkey()
{
    if (MainWindow == 0 || MenuOpen) return;
    HMENU menu = CreatePopupMenu();
    if (menu == 0) return;

    if (InChatView)
    {
        bool hasSelectedMsg = (SelectedMessageIdx >= 0 &&
                               (size_t)SelectedMessageIdx < Messages.size());
        if (hasSelectedMsg)
            AppendMenu(menu, MF_STRING, ID_MENU_MSG_ACTIONS, TEXT("Message actions..."));
        AppendMenu(menu, MF_STRING, ID_MENU_CHECK_NEW, TEXT("Check new (notify)"));
        AppendMenu(menu, MF_STRING, ID_MENU_INSERT_MENTION, TEXT("Insert @mention"));
        AppendMenu(menu, MF_STRING, ID_MENU_OLDER, TEXT("Older messages"));
        if (HistoryPageOffset > 0)
            AppendMenu(menu, MF_STRING, ID_MENU_NEWER, TEXT("Newer messages"));
        AppendMenu(menu, MF_STRING, ID_MENU_REFRESH, TEXT("Refresh"));
        AppendMenu(menu, MF_STRING, ID_MENU_TOGGLE_MARKDOWN,
                   UseMarkdown ? TEXT("Markdown: ON") : TEXT("Markdown: OFF"));
        AppendMenu(menu, MF_STRING, ID_MENU_PING,
                   SendReplyPing ? TEXT("Reply ping: ON") : TEXT("Reply ping: OFF"));
        AppendMenu(menu, MF_SEPARATOR, 0, 0);
    }
    AppendMenu(menu, MF_STRING, ID_MENU_CHECK_UPDATE, TEXT("Check updates"));
    AppendMenu(menu, MF_STRING, ID_MENU_PREFS, TEXT("Preferences"));
    AppendMenu(menu, MF_STRING, ID_MENU_ABOUT, TEXT("About"));
    if (InChatView)
        AppendMenu(menu, MF_STRING, ID_MENU_LOGOUT, TEXT("Logout"));

    POINT pt;
    RECT anchorRect;
    if (MenuBarHwnd != 0 && GetWindowRect(MenuBarHwnd, &anchorRect))
    {
        pt.x = anchorRect.right - 2;
        pt.y = anchorRect.top - 1;
    }
    else
    {
        RECT client;
        GetClientRect(MainWindow, &client);
        pt.x = client.right - 2;
        pt.y = client.bottom - 2;
        ClientToScreen(MainWindow, &pt);
    }

    MenuOpen = true;
    TrackPopupMenu(menu, TPM_RIGHTALIGN | TPM_BOTTOMALIGN,
                   pt.x, pt.y, 0, MainWindow, 0);
    MenuOpen = false;
    DestroyMenu(menu);
    UpdateSoftkeys();
}

static bool InterceptSoftkey(WPARAM key)
{
    if (key == VK_TSOFT1 || key == VK_F1 || key == VK_APP1 || key == VK_APP2)
    {
        OnLeftSoftkey();
        return true;
    }
    if (key == VK_TSOFT2 || key == VK_F2 || key == VK_APP3 || key == VK_APP4)
    {
        OnRightSoftkey();
        return true;
    }
    return false;
}

static bool IsEditControl(HWND hwnd)
{
    return hwnd == ProxyEdit || hwnd == TokenEdit || hwnd == MessageEdit;
}

static bool IsComboControl(HWND hwnd)
{
    return hwnd == GuildList || hwnd == ChannelList;
}

static bool IsButtonControl(HWND hwnd)
{
    return hwnd == ImportTokenButton || hwnd == LoginButton ||
           hwnd == OlderButton || hwnd == NewerButton ||
           hwnd == RefreshButton || hwnd == TypingButton ||
           hwnd == SendButton || hwnd == ReplyButton ||
           hwnd == PingButton || hwnd == EditButton ||
           hwnd == DeleteButton || hwnd == LogoutButton;
}

static bool RunCommandId(int cmdId)
{
    switch (cmdId)
    {
    case ID_SOFT_LEFT:
    case ID_HK_LEFT_F1:
        OnLeftSoftkey();
        return true;
    case ID_SOFT_RIGHT:
    case ID_HK_RIGHT_F2:
        OnRightSoftkey();
        return true;
    case ID_MENU_MSG_ACTIONS:
        MenuOpen = false;
        ShowSelectedMessageActionMenu();
        return true;
    case ID_MENU_CHECK_NEW:
        MenuOpen = false;
        if (SelectedChannel >= 0 && !LastSeenMessageId.empty())
            StartLoadMessages("after", LastSeenMessageId, false, "", true);
        else if (SelectedChannel >= 0)
            StartLoadMessages("", "", true, "", true);
        else
            SetStatus("Select a channel first.");
        return true;
    case ID_MSG_ACT_REPLY:
        MenuOpen = false;
        StartSendChatMessage(true);
        return true;
    case ID_MSG_ACT_EDIT:
        MenuOpen = false;
        StartEditMessage();
        return true;
    case ID_MSG_ACT_DELETE:
        MenuOpen = false;
        StartDeleteMessage();
        return true;
    case ID_MSG_ACT_COPY:
        MenuOpen = false;
        CopySelectedMessageToBox();
        return true;
    case ID_MSG_ACT_MENTION:
        MenuOpen = false;
        MentionSelectedMessageAuthor();
        return true;
    case ID_MSG_ACT_URL:
        MenuOpen = false;
        ShowSelectedMessageUrls();
        return true;
    case ID_MENU_JUMP_REPLY:
        MenuOpen = false;
        JumpToSelectedReply();
        return true;
    case ID_MENU_ATTACHMENTS:
        MenuOpen = false;
        ShowSelectedMessageAttachments();
        return true;
    case ID_MENU_INSERT_MENTION:
        MenuOpen = false;
        ShowMentionPickerDialog();
        return true;
    case ID_MENU_OLDER:
        MenuOpen = false;
        if (!Messages.empty())
        {
            HistoryPageOffset++;
            StartLoadMessages("before", Messages.front().id, false);
        }
        else
            SetStatus("No older messages.");
        return true;
    case ID_MENU_TOGGLE_MARKDOWN:
        MenuOpen = false;
        ToggleMarkdown();
        return true;
    case ID_MENU_CHECK_UPDATE:
        MenuOpen = false;
        StartCheckGitHubUpdates(false);
        return true;
    case ID_MENU_PREFS:
        MenuOpen = false;
        ShowPreferences();
        return true;
    case ID_MENU_ABOUT:
        MenuOpen = false;
        ShowAbout();
        return true;
    case ID_MENU_REFRESH:
        MenuOpen = false;
        HistoryPageOffset = 0;
        if (SelectedChannel >= 0) StartLoadMessages("", "", true);
        else StartLoadGuilds();
        return true;
    case ID_MENU_NEWER:
        MenuOpen = false;
        if (!Messages.empty())
        {
            if (HistoryPageOffset > 0) HistoryPageOffset--;
            StartLoadMessages("after", Messages.back().id, true);
        }
        else
            SetStatus("No newer messages.");
        return true;
    case ID_MENU_TYPING:
        MenuOpen = false;
        SendTypingIndicator();
        return true;
    case ID_MENU_PING:
        MenuOpen = false;
        ToggleReplyPing();
        return true;
    case ID_MENU_LOGOUT:
        MenuOpen = false;
        Logout();
        return true;
    case ID_LOGIN:
        Login();
        return true;
    case ID_IMPORT_TOKEN:
        ImportTokenFromFile();
        return true;
    case ID_OLDER:
        if (!Messages.empty())
        {
            HistoryPageOffset++;
            StartLoadMessages("before", Messages.front().id, false);
        }
        else
            SetStatus("No older messages.");
        return true;
    case ID_NEWER:
        if (!Messages.empty())
        {
            if (HistoryPageOffset > 0) HistoryPageOffset--;
            StartLoadMessages("after", Messages.back().id, true);
        }
        else
            SetStatus("No newer messages.");
        return true;
    case ID_REFRESH:
        HistoryPageOffset = 0;
        if (SelectedChannel >= 0) StartLoadMessages("", "", true);
        else StartLoadGuilds();
        return true;
    case ID_TYPING:
        SendTypingIndicator();
        return true;
    case ID_SEND:
        StartSendChatMessage(false);
        return true;
    case ID_REPLY:
        StartSendChatMessage(true);
        return true;
    case ID_PING:
        ToggleReplyPing();
        return true;
    case ID_EDIT:
        StartEditMessage();
        return true;
    case ID_DELETE:
        StartDeleteMessage();
        return true;
    case ID_LOGOUT:
        Logout();
        return true;
    default:
        return false;
    }
}

static void OnChannelSelectionChanged()
{
    if (UpdatingLists || ChannelList == 0) return;
    int newIdx = (int)SendMessage(ChannelList, CB_GETCURSEL, 0, 0);
    if (newIdx < 0) return;
    if (newIdx == SelectedChannel && !Messages.empty()) return;
    SelectedChannel = newIdx;
    LastSeenMessageId.erase();
    HistoryPageOffset = 0;
    UpdateSendControlsForSelectedChannel();
    StartLoadMessages("", "", true);
}

static LRESULT CALLBACK ButtonSubclassProc(HWND hwnd, UINT msg,
                                           WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS)
        RefreshActionButtonFocusVisuals();
    if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN)
    {
        if (InterceptSoftkey(wParam))
            return 0;
        if (wParam == VK_RETURN || wParam == VK_SPACE)
        {
            RunCommandId(GetDlgCtrlID(hwnd));
            return 0;
        }
        if (wParam == VK_UP || wParam == VK_LEFT)
        {
            CycleFocus(TRUE);
            return 0;
        }
        if (wParam == VK_DOWN || wParam == VK_RIGHT)
        {
            CycleFocus(FALSE);
            return 0;
        }
    }
    if (OrigButtonProc)
        return CallWindowProc(OrigButtonProc, hwnd, msg, wParam, lParam);
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK ListSubclassProc(HWND hwnd, UINT msg,
                                         WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN)
    {
        if (InterceptSoftkey(wParam))
            return 0;

        if (IsComboControl(hwnd))
        {
            BOOL dropped = (BOOL)SendMessage(hwnd, CB_GETDROPPEDSTATE, 0, 0);
            if (!dropped)
            {
                if (wParam == VK_UP)
                {
                    CycleFocus(TRUE);
                    return 0;
                }
                if (wParam == VK_DOWN)
                {
                    CycleFocus(FALSE);
                    return 0;
                }
                if (wParam == VK_RETURN || wParam == VK_SPACE)
                {
                    SendMessage(hwnd, CB_SHOWDROPDOWN, TRUE, 0);
                    return 0;
                }
            }
        }
        else if (hwnd == MessageList)
        {
            int totalRows = (int)SendMessage(MessageList, LB_GETCOUNT, 0, 0);
            if (wParam == VK_UP)
            {
                if (totalRows > 0)
                {
                    int curRow = (int)SendMessage(MessageList, LB_GETCURSEL, 0, 0);
                    if (curRow < 0) curRow = totalRows - 1;
                    if (curRow <= 0 && !Messages.empty())
                    {
                        HistoryPageOffset++;
                        StartLoadMessages("before", Messages.front().id, false);
                        return 0;
                    }
                    if (curRow > 0) --curRow;
                    SendMessage(MessageList, LB_SETCURSEL, (WPARAM)curRow, 0);
                    if ((size_t)curRow < RowToMessageIndex.size())
                        SelectedMessageIdx = RowToMessageIndex[curRow];
                }
                return 0;
            }
            if (wParam == VK_DOWN)
            {
                if (totalRows > 0)
                {
                    int curRow = (int)SendMessage(MessageList, LB_GETCURSEL, 0, 0);
                    if (curRow < 0) curRow = totalRows - 1;
                    else if (curRow + 1 < totalRows) ++curRow;
                    SendMessage(MessageList, LB_SETCURSEL, (WPARAM)curRow, 0);
                    if ((size_t)curRow < RowToMessageIndex.size())
                        SelectedMessageIdx = RowToMessageIndex[curRow];
                }
                return 0;
            }
            if (wParam == VK_RIGHT)
            {
                if (MessageEdit && IsWindowVisible(MessageEdit))
                    SetFocus(MessageEdit);
                return 0;
            }
            if (wParam == VK_LEFT)
            {
                if (ChannelList && IsWindowVisible(ChannelList))
                    SetFocus(ChannelList);
                return 0;
            }
            if (wParam == VK_RETURN)
            {
                if (SelectedMessageIdx >= 0 &&
                    (size_t)SelectedMessageIdx < Messages.size())
                {
                    ShowSelectedMessageActionMenu();
                    return 0;
                }
                if (MessageEdit && IsWindowVisible(MessageEdit))
                    SetFocus(MessageEdit);
                return 0;
            }
        }
    }

    if (hwnd == GuildList && OrigGuildListProc)
        return CallWindowProc(OrigGuildListProc, hwnd, msg, wParam, lParam);
    if (hwnd == ChannelList && OrigChannelListProc)
        return CallWindowProc(OrigChannelListProc, hwnd, msg, wParam, lParam);
    if (hwnd == MessageList && OrigMessageListProc)
        return CallWindowProc(OrigMessageListProc, hwnd, msg, wParam, lParam);
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK EditSubclassProc(HWND hwnd, UINT msg,
                                         WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS)
        RefreshActionButtonFocusVisuals();
    if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN)
    {
        if (InterceptSoftkey(wParam))
            return 0;
        if (wParam == VK_ESCAPE)
        {
            SendMessage(hwnd, WM_KEYDOWN, VK_BACK, lParam);
            SendMessage(hwnd, WM_KEYUP, VK_BACK, lParam);
            return 0;
        }
        if (wParam == VK_BACK)
        {
            if (hwnd == ProxyEdit && OrigProxyEditProc)
                return CallWindowProc(OrigProxyEditProc, hwnd, msg, wParam, lParam);
            if (hwnd == TokenEdit && OrigTokenEditProc)
                return CallWindowProc(OrigTokenEditProc, hwnd, msg, wParam, lParam);
            if (hwnd == MessageEdit && OrigMessageEditProc)
                return CallWindowProc(OrigMessageEditProc, hwnd, msg, wParam, lParam);
        }
        if (wParam == VK_UP)
        {
            CycleFocus(TRUE);
            return 0;
        }
        if (wParam == VK_DOWN)
        {
            CycleFocus(FALSE);
            return 0;
        }
        if (wParam == VK_RETURN)
            return 0;
    }
    if (msg == WM_CHAR && wParam == VK_RETURN)
        return 0;

    if (hwnd == ProxyEdit && OrigProxyEditProc)
        return CallWindowProc(OrigProxyEditProc, hwnd, msg, wParam, lParam);
    if (hwnd == TokenEdit && OrigTokenEditProc)
        return CallWindowProc(OrigTokenEditProc, hwnd, msg, wParam, lParam);
    if (hwnd == MessageEdit && OrigMessageEditProc)
        return CallWindowProc(OrigMessageEditProc, hwnd, msg, wParam, lParam);
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

static void HideCloseButton(HWND window)
{
    if (window != 0)
        SHDoneButton(window, SHDB_HIDE);
}

static void UnregisterSoftkeyHotkeys(HWND window)
{
    if (window == 0) return;
    UnregisterHotKey(window, ID_SOFT_LEFT);
    UnregisterHotKey(window, ID_SOFT_RIGHT);
    UnregisterHotKey(window, ID_HK_LEFT_F1);
    UnregisterHotKey(window, ID_HK_RIGHT_F2);
}

static void SetSoftkeyOverrides(HWND window, bool enabled)
{
    if (window == 0) return;

    if (MenuBarHwnd != 0)
    {
        DWORD flag = enabled ? (SHMBOF_NODEFAULT | SHMBOF_NOTIFY) : 0;
        SendMessage(MenuBarHwnd, SHCMBM_OVERRIDEKEY, VK_TSOFT1,
                    MAKELPARAM(flag, SHMBOF_NODEFAULT | SHMBOF_NOTIFY));
        SendMessage(MenuBarHwnd, SHCMBM_OVERRIDEKEY, VK_TSOFT2,
                    MAKELPARAM(flag, SHMBOF_NODEFAULT | SHMBOF_NOTIFY));
    }

    if (enabled)
    {
        RegisterHotKey(window, ID_SOFT_LEFT, 0, VK_TSOFT1);
        RegisterHotKey(window, ID_SOFT_RIGHT, 0, VK_TSOFT2);
        RegisterHotKey(window, ID_HK_LEFT_F1, 0, VK_F1);
        RegisterHotKey(window, ID_HK_RIGHT_F2, 0, VK_F2);
    }
    else
    {
        UnregisterSoftkeyHotkeys(window);
    }
}

static void ApplySoftkeyLabel(HWND menuBar, int index, int cmdId,
                             const TCHAR* text)
{
    if (menuBar == 0) return;

    int existingCount = (int)SendMessage(menuBar, TB_BUTTONCOUNT, 0, 0);
    if (existingCount <= index)
    {
        TBBUTTON tb;
        ZeroMemory(&tb, sizeof(tb));
        tb.iBitmap = I_IMAGENONE;
        tb.idCommand = cmdId;
        tb.fsState = TBSTATE_ENABLED;
        tb.fsStyle = TBSTYLE_BUTTON | TBSTYLE_AUTOSIZE;
        tb.iString = (INT_PTR)text;
        SendMessage(menuBar, TB_INSERTBUTTON, (WPARAM)index, (LPARAM)&tb);
    }

    TBBUTTONINFO tbi;
    ZeroMemory(&tbi, sizeof(tbi));
    tbi.cbSize = sizeof(tbi);
    tbi.dwMask = TBIF_TEXT | TBIF_STATE;
    tbi.fsState = TBSTATE_ENABLED;
    tbi.pszText = (LPTSTR)text;
    SendMessage(menuBar, TB_SETBUTTONINFO, (WPARAM)cmdId, (LPARAM)&tbi);
}

static void SetupSmartphoneSoftkeys(HWND window)
{
    if (window == 0) return;

    if (MenuBarHwnd == 0)
    {
        SHMENUBARINFO mbi;
        ZeroMemory(&mbi, sizeof(mbi));
        mbi.cbSize = sizeof(mbi);
        mbi.hwndParent = window;
        mbi.dwFlags = SHCMBF_EMPTYBAR;
        if (SHCreateMenuBar(&mbi))
        {
            MenuBarHwnd = mbi.hwndMB;
            LONG style = GetWindowLong(MenuBarHwnd, GWL_STYLE);
            SetWindowLong(MenuBarHwnd, GWL_STYLE, style | TBSTYLE_LIST);
            ApplySoftkeyLabel(MenuBarHwnd, 0, ID_SOFT_LEFT, TEXT("Exit"));
            ApplySoftkeyLabel(MenuBarHwnd, 1, ID_SOFT_RIGHT, TEXT("Menu"));
            SendMessage(MenuBarHwnd, TB_AUTOSIZE, 0, 0);
        }
    }

    SetSoftkeyOverrides(window, true);
    UpdateSoftkeys();
}

static void CleanupSmartphoneSoftkeys(HWND window)
{
    SetSoftkeyOverrides(window, false);
    if (MenuBarHwnd != 0)
    {
        DestroyWindow(MenuBarHwnd);
        MenuBarHwnd = 0;
    }
}

static void CloseActiveMenu()
{
    if (MenuOpen && MainWindow != 0)
    {
        SendMessage(MainWindow, WM_CANCELMODE, 0, 0);
        MenuOpen = false;
    }
}

static void UpdateSoftkeys()
{
    if (MenuBarHwnd != 0)
    {
        LONG style = GetWindowLong(MenuBarHwnd, GWL_STYLE);
        SetWindowLong(MenuBarHwnd, GWL_STYLE, style | TBSTYLE_LIST);
        ApplySoftkeyLabel(MenuBarHwnd, 0, ID_SOFT_LEFT, TEXT("Exit"));
        ApplySoftkeyLabel(MenuBarHwnd, 1, ID_SOFT_RIGHT, TEXT("Menu"));
        SendMessage(MenuBarHwnd, TB_AUTOSIZE, 0, 0);

        ShowWindow(MenuBarHwnd, SW_SHOW);
        InvalidateRect(MenuBarHwnd, 0, TRUE);
        UpdateWindow(MenuBarHwnd);
    }
}

static void ForceFullScreenRedraw()
{
    if (MainWindow == 0 || !IsWindow(MainWindow)) return;
    EnsureTaskbarVisible(MainWindow);
    ApplyFontsToControls();
    Layout(MainWindow);
    if (InChatView && !Messages.empty())
    {
        int newW = GetMessageListInnerWidth(MessageList);
        if (newW != LastWrappedWidth)
            PopulateMessageList(false);
    }
    UpdateSoftkeys();
    RedrawWindow(MainWindow, 0, 0,
                 RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

static void BuildFocusOrder(std::vector<HWND>& out)
{
    out.clear();
    HWND candidates[12];
    int count = 0;

    if (!InChatView)
    {
        candidates[count++] = ProxyEdit;
        candidates[count++] = TokenEdit;
        candidates[count++] = ImportTokenButton;
        candidates[count++] = LoginButton;
    }
    else
    {
        candidates[count++] = GuildList;
        candidates[count++] = ChannelList;
        candidates[count++] = MessageList;
        candidates[count++] = MessageEdit;
        candidates[count++] = SendButton;
        candidates[count++] = ReplyButton;
        candidates[count++] = EditButton;
        candidates[count++] = DeleteButton;
    }

    int i = 0;
    for (i = 0; i < count; ++i)
    {
        HWND h = candidates[i];
        if (h != 0 && IsWindowVisible(h) && IsWindowEnabled(h))
            out.push_back(h);
    }
}

static void CycleFocus(BOOL previous)
{
    std::vector<HWND> order;
    BuildFocusOrder(order);
    if (order.empty()) return;

    HWND current = GetFocus();
    int found = -1;
    size_t i = 0;
    for (i = 0; i < order.size(); ++i)
    {
        if (order[i] == current)
        {
            found = (int)i;
            break;
        }
    }

    int n = (int)order.size();
    int nextIdx = 0;
    if (found < 0)
        nextIdx = previous ? (n - 1) : 0;
    else if (previous)
        nextIdx = (found - 1 + n) % n;
    else
        nextIdx = (found + 1) % n;

    SetFocus(order[nextIdx]);
    RefreshActionButtonFocusVisuals();
}

static bool HandleSmartphoneKeyDown(WPARAM key)
{
    if (InterceptSoftkey(key))
        return true;

    HWND focused = GetFocus();

    if (key == VK_TAB)
    {
        CycleFocus((GetKeyState(VK_SHIFT) & 0x8000) != 0);
        return true;
    }

    if (key == VK_BACK)
    {
        if (IsEditControl(focused))
            return false;
        return true;
    }

    if (key == VK_ESCAPE)
    {
        if (IsEditControl(focused))
        {
            SendMessage(focused, WM_KEYDOWN, VK_BACK, 0);
            SendMessage(focused, WM_KEYUP, VK_BACK, 0);
        }
        return true;
    }

    if (key == VK_RETURN)
    {
        if (IsEditControl(focused))
            return true;
        if (IsButtonControl(focused))
        {
            int ctrlId = GetDlgCtrlID(focused);
            if (!RunCommandId(ctrlId))
                SendMessage(focused, BM_CLICK, 0, 0);
            return true;
        }
    }

    if (key == VK_SPACE)
    {
        if (IsButtonControl(focused))
        {
            int ctrlId = GetDlgCtrlID(focused);
            if (!RunCommandId(ctrlId))
                SendMessage(focused, BM_CLICK, 0, 0);
            return true;
        }
    }

    if (key == VK_UP)
    {
        if (focused != MessageList)
        {
            CycleFocus(TRUE);
            return true;
        }
    }

    if (key == VK_DOWN)
    {
        if (focused != MessageList)
        {
            CycleFocus(FALSE);
            return true;
        }
    }

    if (!IsEditControl(focused) && !IsComboControl(focused) &&
        focused != MessageList)
    {
        if (key == VK_RIGHT)
        {
            CycleFocus(FALSE);
            return true;
        }
        if (key == VK_LEFT)
        {
            CycleFocus(TRUE);
            return true;
        }
    }

    return false;
}

static void ShowLogin()
{
    InChatView = false;
    ShowWindow(ProxyLabel, SW_SHOW);
    ShowWindow(ProxyEdit, SW_SHOW);
    ShowWindow(TokenLabel, SW_SHOW);
    ShowWindow(TokenEdit, SW_SHOW);
    ShowWindow(ImportTokenButton, SW_SHOW);
    ShowWindow(LoginButton, SW_SHOW);
    ShowWindow(StatusText, SW_SHOW);

    ShowWindow(GuildList, SW_HIDE);
    ShowWindow(ChannelList, SW_HIDE);
    ShowWindow(MessageList, SW_HIDE);
    ShowWindow(MessageEdit, SW_HIDE);
    ShowWindow(OlderButton, SW_HIDE);
    ShowWindow(NewerButton, SW_HIDE);
    ShowWindow(RefreshButton, SW_HIDE);
    ShowWindow(TypingButton, SW_HIDE);
    ShowWindow(SendButton, SW_HIDE);
    ShowWindow(ReplyButton, SW_HIDE);
    ShowWindow(PingButton, SW_HIDE);
    ShowWindow(EditButton, SW_HIDE);
    ShowWindow(DeleteButton, SW_HIDE);
    ShowWindow(LogoutButton, SW_HIDE);

    Layout(MainWindow);
    UpdateSoftkeys();
    SetStatus("Proxy: " + ResolveEffectiveProxy());
    if (ProxyEdit) SetFocus(ProxyEdit);
    RefreshActionButtonFocusVisuals();
}

static void ShowChat()
{
    InChatView = true;
    ShowWindow(ProxyLabel, SW_HIDE);
    ShowWindow(ProxyEdit, SW_HIDE);
    ShowWindow(TokenLabel, SW_HIDE);
    ShowWindow(TokenEdit, SW_HIDE);
    ShowWindow(ImportTokenButton, SW_HIDE);
    ShowWindow(LoginButton, SW_HIDE);

    ShowWindow(GuildList, SW_SHOW);
    ShowWindow(ChannelList, SW_SHOW);
    ShowWindow(StatusText, SW_SHOW);
    ShowWindow(MessageList, SW_SHOW);
    ShowWindow(MessageEdit, SW_SHOW);
    ShowWindow(SendButton, SW_SHOW);
    ShowWindow(ReplyButton, SW_SHOW);
    ShowWindow(EditButton, SW_SHOW);
    ShowWindow(DeleteButton, SW_SHOW);

    ShowWindow(OlderButton, SW_HIDE);
    ShowWindow(NewerButton, SW_HIDE);
    ShowWindow(RefreshButton, SW_HIDE);
    ShowWindow(TypingButton, SW_HIDE);
    ShowWindow(PingButton, SW_HIDE);
    ShowWindow(LogoutButton, SW_HIDE);

    Layout(MainWindow);
    UpdateSendControlsForSelectedChannel();
    UpdateSoftkeys();
    UpdateDefaultStatusLine();
    if (GuildList) SetFocus(GuildList);
    RefreshActionButtonFocusVisuals();
}

static void AddComboItem(HWND combo, const std::string& value)
{
    TString wide(Utf8ToWide(value));
    SendMessage(combo, CB_ADDSTRING, 0, (LPARAM)wide.c_str());
}

static std::string BuildDmChannelName(const JsonValue& item)
{
    std::string explicitName = JsonString(item, "name", "");
    if (!explicitName.empty()) return explicitName;

    const JsonValue& recipients = item.Get("recipients");
    std::string combined;
    int i = 0;
    for (i = 0; i < recipients.Count(); ++i)
    {
        std::string rName = JsonString(recipients.At(i), "global_name", "");
        if (rName.empty())
            rName = JsonString(recipients.At(i), "username", "");
        if (rName.empty()) continue;
        if (!combined.empty()) combined += ", ";
        combined += rName;
    }
    return combined.empty() ? "Direct Message" : combined;
}

static void SelectMessageById(const std::string& targetId)
{
    if (targetId.empty() || MessageList == 0) return;
    size_t i = 0;
    for (i = 0; i < Messages.size(); ++i)
    {
        if (Messages[i].id == targetId)
        {
            SelectedMessageIdx = (int)i;
            int row = FindFirstRowForMessage((int)i);
            if (row >= 0)
            {
                SendMessage(MessageList, LB_SETCURSEL, (WPARAM)row, 0);
                int topIdx = row - 1;
                if (topIdx < 0) topIdx = 0;
                SendMessage(MessageList, LB_SETTOPINDEX, (WPARAM)topIdx, 0);
            }
            SetStatus("Jumped to reply");
            return;
        }
    }
}

static void JumpToSelectedReply()
{
    if (SelectedMessageIdx < 0 || (size_t)SelectedMessageIdx >= Messages.size())
    {
        SetStatus("No message selected.");
        return;
    }
    const Message& m = Messages[SelectedMessageIdx];
    if (m.replyToId.empty())
    {
        SetStatus("Not a reply.");
        return;
    }

    size_t i = 0;
    for (i = 0; i < Messages.size(); ++i)
    {
        if (Messages[i].id == m.replyToId)
        {
            SelectMessageById(m.replyToId);
            return;
        }
    }

    StartLoadMessages("around", m.replyToId, false, m.replyToId);
}

static void CopySelectedMessageToBox()
{
    if (SelectedMessageIdx < 0 || (size_t)SelectedMessageIdx >= Messages.size())
    {
        SetStatus("No message selected.");
        return;
    }
    const Message& m = Messages[SelectedMessageIdx];
    if (m.content.empty())
    {
        SetStatus("Message has no text.");
        return;
    }
    try
    {
        TString wide = Utf8ToWide(m.content);
        SetWindowText(MessageEdit, wide.c_str());
        SetFocus(MessageEdit);
        int len = (int)wide.size();
        SendMessage(MessageEdit, EM_SETSEL, (WPARAM)len, (LPARAM)len);
        SetStatus("Copied message text");
    }
    catch (const std::string&)
    {
        SetStatus("Copy failed.");
    }
}

static void MentionSelectedMessageAuthor()
{
    if (SelectedMessageIdx < 0 || (size_t)SelectedMessageIdx >= Messages.size())
    {
        SetStatus("No message selected.");
        return;
    }
    const Message& m = Messages[SelectedMessageIdx];
    if (m.authorId.empty())
    {
        SetStatus("Author ID unavailable.");
        return;
    }
    InsertTextAtMessageCaret("<@" + m.authorId + ">");
}

static void ShowSelectedMessageUrls()
{
    if (SelectedMessageIdx < 0 || (size_t)SelectedMessageIdx >= Messages.size())
    {
        SetStatus("No message selected.");
        return;
    }
    const Message& m = Messages[SelectedMessageIdx];
    std::string url = ExtractFirstUrlFromText(m.content);
    if (url.empty())
    {
        SetStatus("No URL in message.");
        return;
    }
    try
    {
        std::string prompt = "URL found:\r\n" + url +
                             "\r\n\r\nCopy URL into message box?";
        TString widePrompt = Utf8ToWide(prompt);
        if (ShowSystemDialog(widePrompt.c_str(), TEXT("Message URL"),
                             MB_YESNO | MB_ICONINFORMATION) == IDYES)
        {
            InsertTextAtMessageCaret(url);
        }
    }
    catch (const std::string&)
    {
        SetStatus("URL display error.");
    }
}

static void ShowSelectedMessageActionMenu()
{
    if (MainWindow == 0 || MenuOpen || !InChatView) return;
    if (SelectedMessageIdx < 0 || (size_t)SelectedMessageIdx >= Messages.size())
    {
        SetStatus("Select a message first.");
        return;
    }

    const Message& m = Messages[SelectedMessageIdx];
    bool isOwnMessage = (!CurrentUserId.empty() && m.authorId == CurrentUserId);
    bool hasUrl = !ExtractFirstUrlFromText(m.content).empty();

    HMENU menu = CreatePopupMenu();
    if (menu == 0) return;

    AppendMenu(menu, MF_STRING, ID_MSG_ACT_REPLY, TEXT("Reply"));
    if (!m.content.empty())
        AppendMenu(menu, MF_STRING, ID_MSG_ACT_COPY, TEXT("Copy text to box"));
    if (!m.authorId.empty())
        AppendMenu(menu, MF_STRING, ID_MSG_ACT_MENTION, TEXT("Mention author"));
    if (hasUrl)
        AppendMenu(menu, MF_STRING, ID_MSG_ACT_URL, TEXT("Open/copy URL"));
    if (!m.replyToId.empty())
        AppendMenu(menu, MF_STRING, ID_MENU_JUMP_REPLY, TEXT("Jump to reply"));
    if (!m.attachments.empty())
        AppendMenu(menu, MF_STRING, ID_MENU_ATTACHMENTS, TEXT("Attachments"));

    if (isOwnMessage || CurrentUserId.empty())
    {
        AppendMenu(menu, MF_SEPARATOR, 0, 0);
        AppendMenu(menu, MF_STRING, ID_MSG_ACT_EDIT, TEXT("Edit message"));
        AppendMenu(menu, MF_STRING, ID_MSG_ACT_DELETE, TEXT("Delete message"));
    }

    POINT pt;
    RECT listRect;
    if (MessageList != 0 && GetWindowRect(MessageList, &listRect))
    {
        pt.x = listRect.right - 2;
        pt.y = listRect.bottom - 2;
    }
    else
    {
        RECT client;
        GetClientRect(MainWindow, &client);
        pt.x = client.right - 2;
        pt.y = client.bottom - 2;
        ClientToScreen(MainWindow, &pt);
    }

    MenuOpen = true;
    TrackPopupMenu(menu, TPM_RIGHTALIGN | TPM_BOTTOMALIGN,
                   pt.x, pt.y, 0, MainWindow, 0);
    MenuOpen = false;
    DestroyMenu(menu);
    UpdateSoftkeys();
}

static void ShowSelectedMessageAttachments()
{
    if (SelectedMessageIdx < 0 || (size_t)SelectedMessageIdx >= Messages.size())
    {
        SetStatus("No message selected.");
        return;
    }
    const Message& m = Messages[SelectedMessageIdx];
    if (m.attachments.empty())
    {
        SetStatus("No attachments.");
        return;
    }

    std::string summary;
    size_t i = 0;
    for (i = 0; i < m.attachments.size(); ++i)
    {
        const AttachmentInfo& att = m.attachments[i];
        std::string fname = att.filename.empty() ? "file" : att.filename;
        char idxBuf[32];
        sprintf(idxBuf, "%u. %s ",
                (unsigned int)(i + 1), ClassifyAttachmentType(fname));
        summary += idxBuf + fname;

        std::string sizeFormatted = FormatByteSize(att.sizeStr);
        if (!sizeFormatted.empty())
            summary += "\r\nSize: " + sizeFormatted;
        if (!att.url.empty())
            summary += "\r\nURL: " + att.url;
        summary += "\r\n\r\n";
    }

    std::string firstUrl;
    for (i = 0; i < m.attachments.size(); ++i)
    {
        if (!m.attachments[i].url.empty())
        {
            firstUrl = m.attachments[i].url;
            break;
        }
    }

    try
    {
        if (!firstUrl.empty())
        {
            summary += "Copy first attachment URL into message box?";
            TString widePrompt = Utf8ToWide(summary);
            int choice = ShowSystemDialog(widePrompt.c_str(), TEXT("Attachments"),
                                          MB_YESNO | MB_ICONINFORMATION);
            if (choice == IDYES)
                InsertTextAtMessageCaret(firstUrl);
        }
        else
        {
            TString wideSummary = Utf8ToWide(summary);
            ShowSystemDialog(wideSummary.c_str(), TEXT("Attachments"),
                             MB_OK | MB_ICONINFORMATION);
        }
    }
    catch (const std::string&)
    {
        SetStatus("Attachment display error.");
    }
}

static void InsertTextAtMessageCaret(const std::string& textToInsert)
{
    if (MessageEdit == 0 || textToInsert.empty()) return;

    std::string oldUtf8 = ReadControlUtf8(MessageEdit);
    DWORD selStart = 0, selEnd = 0;
    SendMessage(MessageEdit, EM_GETSEL, (WPARAM)&selStart, (LPARAM)&selEnd);

    TString oldWide = Utf8ToWide(oldUtf8);
    int caret = (int)selStart;
    if (caret < 0) caret = 0;
    if (caret > (int)oldWide.size()) caret = (int)oldWide.size();

    TString beforeW = oldWide.substr(0, caret);
    TString afterW = oldWide.substr(caret);
    std::string before = WideToUtf8(beforeW);
    std::string after = WideToUtf8(afterW);

    bool needLeadingSpace = (!before.empty() &&
                             std::string(" ([{").find(before[before.size() - 1]) == std::string::npos);
    bool needTrailingSpace = (after.empty() ||
                              std::string(" )]}").find(after[0]) == std::string::npos);

    std::string added;
    if (needLeadingSpace) added += " ";
    added += textToInsert;
    if (needTrailingSpace) added += " ";

    std::string nextUtf8 = before + added + after;
    TString nextWide = Utf8ToWide(nextUtf8);
    SetWindowText(MessageEdit, nextWide.c_str());

    int newCaret = caret + (int)Utf8ToWide(added).size();
    SetFocus(MessageEdit);
    SendMessage(MessageEdit, EM_SETSEL, (WPARAM)newCaret, (LPARAM)newCaret);
    SetStatus("Inserted " + textToInsert);
}

static void ShowMentionPickerDialog()
{
    std::vector<MentionEntry> candidates;
    size_t i = 0;
    for (i = 0; i < Messages.size() && candidates.size() < 6; ++i)
    {
        if (Messages[i].authorId.empty() || Messages[i].author.empty()) continue;
        bool seen = false;
        size_t j = 0;
        for (j = 0; j < candidates.size(); ++j)
        {
            if (candidates[j].id == Messages[i].authorId)
            {
                seen = true;
                break;
            }
        }
        if (!seen)
        {
            MentionEntry e;
            e.id = Messages[i].authorId;
            e.displayName = Messages[i].author;
            candidates.push_back(e);
        }
    }

    for (i = 0; i < candidates.size() && i < 4; ++i)
    {
        std::string prompt = "Insert @" + candidates[i].displayName + "?\r\n"
                             "(No = next recent author or search guild)";
        TString widePrompt = Utf8ToWide(prompt);
        int ans = ShowSystemDialog(widePrompt.c_str(), TEXT("Insert @mention"),
                                   MB_YESNO | MB_ICONQUESTION);
        if (ans == IDYES)
        {
            InsertTextAtMessageCaret("<@" + candidates[i].id + ">");
            return;
        }
    }

    if (SelectedGuild >= 0 && (size_t)SelectedGuild < Guilds.size() &&
        Guilds[SelectedGuild].id != "@me")
    {
        std::string typed = ReadControlUtf8(MessageEdit);
        size_t atPos = typed.rfind('@');
        std::string query = "a";
        if (atPos != std::string::npos && atPos + 1 < typed.size())
        {
            std::string tail = typed.substr(atPos + 1);
            size_t sp = tail.find_first_of(" \t\r\n");
            if (sp != std::string::npos) tail = tail.substr(0, sp);
            if (!tail.empty()) query = tail;
        }
        StartSearchMembersForMention(query);
    }
    else
    {
        SetStatus("No guild members to search in DM.");
    }
}

static void PopulateMessageList(bool selectNewest,
                                const std::string& focusMessageId)
{
    if (MessageList == 0 || !IsWindow(MessageList)) return;

    SendMessage(MessageList, WM_SETREDRAW, FALSE, 0);
    SendMessage(MessageList, LB_RESETCONTENT, 0, 0);
    RowToMessageIndex.clear();

    if (Messages.empty())
    {
        SelectedMessageIdx = -1;
        SendMessage(MessageList, WM_SETREDRAW, TRUE, 0);
        InvalidateRect(MessageList, 0, TRUE);
        return;
    }

    LastSeenMessageId = Messages.back().id;

    if (selectNewest || SelectedMessageIdx < 0 ||
        (size_t)SelectedMessageIdx >= Messages.size())
    {
        SelectedMessageIdx = (int)Messages.size() - 1;
    }

    int availW = GetMessageListInnerWidth(MessageList);
    LastWrappedWidth = availW;

    HDC hdc = GetDC(MessageList);
    HFONT font = UiFont ? UiFont : (HFONT)GetStockObject(SYSTEM_FONT);
    HFONT oldFont = (hdc != 0 && font != 0) ? (HFONT)SelectObject(hdc, font) : 0;

    std::vector<TString> rows;
    size_t idx = 0;
    for (idx = 0; idx < Messages.size(); ++idx)
    {
        std::string line = PrepareEmojiForDevice(BuildMessageListLine(Messages[idx]));
        TString wideLine;
        try { wideLine = Utf8ToWide(line); }
        catch (const std::string&) { wideLine = TEXT("(message)"); }

        SplitWideTextIntoWrappedRows(hdc, wideLine, availW, rows);
        size_t r = 0;
        for (r = 0; r < rows.size(); ++r)
        {
            SendMessage(MessageList, LB_ADDSTRING, 0, (LPARAM)rows[r].c_str());
            RowToMessageIndex.push_back((int)idx);
        }
    }

    if (oldFont != 0 && hdc != 0)
        SelectObject(hdc, oldFont);
    if (hdc != 0)
        ReleaseDC(MessageList, hdc);

    SendMessage(MessageList, WM_SETREDRAW, TRUE, 0);

    if (!focusMessageId.empty())
    {
        SelectMessageById(focusMessageId);
        InvalidateRect(MessageList, 0, TRUE);
        return;
    }

    int totalRows = (int)SendMessage(MessageList, LB_GETCOUNT, 0, 0);
    if (totalRows > 0)
    {
        int targetRow = selectNewest
            ? (totalRows - 1)
            : FindLastRowForMessage(SelectedMessageIdx);
        if (targetRow < 0 || targetRow >= totalRows)
            targetRow = totalRows - 1;

        SendMessage(MessageList, LB_SETCURSEL, (WPARAM)targetRow, 0);
        if (selectNewest)
        {
            int topIdx = totalRows - 5;
            if (topIdx < 0) topIdx = 0;
            SendMessage(MessageList, LB_SETTOPINDEX, (WPARAM)topIdx, 0);
        }
        if ((size_t)targetRow < RowToMessageIndex.size())
            SelectedMessageIdx = RowToMessageIndex[targetRow];
    }
    InvalidateRect(MessageList, 0, TRUE);
}

static std::string ExtractReleaseExeAsset(const JsonValue& rel,
                                          std::string& outName)
{
    outName = "Discofi.exe";
    const JsonValue& assets = rel.Get("assets");
    if (assets.GetType() == JsonValue::Array)
    {
        int i = 0;
        for (i = 0; i < assets.Count(); ++i)
        {
            const JsonValue& asset = assets.At(i);
            std::string name = JsonString(asset, "name", "");
            std::string url = JsonString(asset, "browser_download_url", "");
            if (url.empty())
                url = JsonString(asset, "url", "");
            if (!url.empty() && EndsWithIgnoreCase(name, ".exe"))
            {
                outName = SanitizeExeFilename(name);
                return url;
            }
        }
    }
    return "";
}

static std::string DownloadExeToSameFolder(const std::string& proxy,
                                          const std::string& assetUrl,
                                          const std::string& assetName)
{
    if (assetUrl.empty())
        throw std::string("No .exe download URL found in release.");

    std::string safeName = SanitizeExeFilename(assetName);
    std::string tempName = safeName + ".tmp";

    TString finalPathW = GetAppFolderFile(safeName.c_str());
    TString tempPathW = GetAppFolderFile(tempName.c_str());

    DiscordApi api(proxy, "");
    std::string binaryData = api.GetUrlRaw(assetUrl);
    if (binaryData.empty())
        throw std::string("Downloaded .exe is empty.");

    HANDLE hFile = CreateFile(tempPathW.c_str(), GENERIC_WRITE, 0, 0,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (hFile == INVALID_HANDLE_VALUE)
        throw std::string("Could not create temporary .exe file.");

    DWORD written = 0;
    BOOL ok = WriteFile(hFile, binaryData.data(), (DWORD)binaryData.size(),
                        &written, 0);
    CloseHandle(hFile);

    if (!ok || written != (DWORD)binaryData.size())
    {
        DeleteFile(tempPathW.c_str());
        throw std::string("Failed writing downloaded .exe.");
    }

    DeleteFile(finalPathW.c_str());
    if (!MoveFile(tempPathW.c_str(), finalPathW.c_str()))
    {
        DeleteFile(tempPathW.c_str());
        throw std::string("Could not save .exe in app folder.");
    }

    return WideToUtf8(finalPathW);
}

static DWORD WINAPI AsyncWorkerProc(LPVOID param)
{
    WorkerArgs* args = (WorkerArgs*)param;
    AsyncJobResult* res = new AsyncJobResult();
    res->op = args->op;
    res->ok = false;
    res->selectNewest = args->selectNewest;
    res->notifyOnNew = args->notifyOnNew;
    res->focusMessageId = args->focusMessageId;
    res->exeAssetUrl = args->exeAssetUrl;
    res->exeAssetName = args->exeAssetName;

    try
    {
        if (args->op == ASYNC_CHECK_UPDATE)
        {
            DiscordApi ghApi(args->proxy, "");
            JsonValue rel = ghApi.GetUrl(
                "https://api.github.com/repos/u19731/Discofi-WM2003SE-Native/releases/latest");
            res->latestTag = JsonString(rel, "tag_name", "");
            res->releaseUrl = JsonString(rel, "html_url",
                "https://github.com/u19731/Discofi-WM2003SE-Native/releases");
            if (res->latestTag.empty())
                throw std::string("No release tag found.");
            res->exeAssetUrl = ExtractReleaseExeAsset(rel, res->exeAssetName);
            res->ok = true;
        }
        else if (args->op == ASYNC_DOWNLOAD_UPDATE)
        {
            res->downloadedPath = DownloadExeToSameFolder(
                args->proxy, args->exeAssetUrl, args->exeAssetName);
            res->ok = true;
        }
        else if (args->op == ASYNC_SEARCH_MEMBERS)
        {
            DiscordApi api(args->proxy, args->token);
            JsonValue list = api.Get(
                std::string("/guilds/") + args->guildId +
                "/members/search?query=" + args->query + "&limit=8");
            int i = 0;
            for (i = 0; i < list.Count(); ++i)
            {
                const JsonValue& member = list.At(i);
                const JsonValue& user = member.Get("user");
                MentionEntry m;
                m.id = JsonString(user, "id", "");
                m.displayName = JsonString(member, "nick", "");
                if (m.displayName.empty())
                    m.displayName = JsonString(user, "global_name", "");
                if (m.displayName.empty())
                    m.displayName = JsonString(user, "username", "");
                if (!m.id.empty() && !m.displayName.empty())
                    res->members.push_back(m);
            }
            res->ok = true;
        }
        else
        {
            DiscordApi api(args->proxy, args->token);
            if (args->op == ASYNC_GUILDS)
            {
                JsonValue list = api.Get("/users/@me/guilds");
                Guild direct;
                direct.id = "@me";
                direct.name = "Direct Messages";
                res->guilds.push_back(direct);
                int i = 0;
                for (i = 0; i < list.Count(); ++i)
                {
                    const JsonValue& item = list.At(i);
                    Guild g;
                    g.id = JsonString(item, "id", "");
                    g.name = JsonString(item, "name", "Server");
                    if (!g.id.empty()) res->guilds.push_back(g);
                }
                res->ok = true;
            }
            else if (args->op == ASYNC_CHANNELS)
            {
                JsonValue list = (args->guildId == "@me")
                    ? api.Get("/users/@me/channels")
                    : api.Get(std::string("/guilds/") + args->guildId + "/channels");

                std::vector<std::pair<std::string, std::string> > categories;
                int i = 0;
                for (i = 0; i < list.Count(); ++i)
                {
                    const JsonValue& item = list.At(i);
                    if (JsonString(item, "type", "") == "4")
                    {
                        std::string cid = JsonString(item, "id", "");
                        std::string cname = JsonString(item, "name", "");
                        if (!cid.empty() && !cname.empty())
                            categories.push_back(std::make_pair(cid, cname));
                    }
                }

                for (i = 0; i < list.Count(); ++i)
                {
                    const JsonValue& item = list.At(i);
                    Channel ch;
                    ch.id = JsonString(item, "id", "");
                    ch.isDm = (args->guildId == "@me");
                    std::string type = JsonString(item, "type", "");
                    if (type == "2" || type == "4" || type == "13" || ch.id.empty())
                        continue;
                    if (ch.isDm)
                    {
                        ch.name = BuildDmChannelName(item);
                    }
                    else
                    {
                        ch.name = JsonString(item, "name", "channel");
                        std::string parentId = JsonString(item, "parent_id", "");
                        size_t c = 0;
                        for (c = 0; c < categories.size(); ++c)
                        {
                            if (categories[c].first == parentId)
                            {
                                ch.categoryName = categories[c].second;
                                break;
                            }
                        }
                    }
                    EvaluateChannelSendPermission(item, args->guildId, ch);
                    res->channels.push_back(ch);
                }
                res->ok = true;
            }
            else if (args->op == ASYNC_MESSAGES)
            {
                JsonValue list = api.Get(args->path);
                int i = 0;
                for (i = list.Count() - 1; i >= 0; --i)
                {
                    const JsonValue& item = list.At(i);
                    Message msg;
                    msg.id = JsonString(item, "id", "");
                    msg.content = JsonString(item, "content", "");
                    msg.edited = (item.Get("edited_timestamp").GetType() == JsonValue::String);
                    msg.showAuthor = true;

                    const JsonValue& author = item.Get("author");
                    msg.authorId = JsonString(author, "id", "");
                    msg.author = JsonString(author, "global_name", "");
                    if (msg.author.empty())
                        msg.author = JsonString(author, "username", "User");

                    const JsonValue& ref = item.Get("message_reference");
                    msg.replyToId = JsonString(ref, "message_id", "");
                    const JsonValue& refMsg = item.Get("referenced_message");
                    if (refMsg.GetType() == JsonValue::Object)
                    {
                        const JsonValue& refAuthor = refMsg.Get("author");
                        msg.replyAuthor = JsonString(refAuthor, "global_name", "");
                        if (msg.replyAuthor.empty())
                            msg.replyAuthor = JsonString(refAuthor, "username", "");
                    }

                    const JsonValue& atts = item.Get("attachments");
                    if (atts.GetType() == JsonValue::Array)
                    {
                        int a = 0;
                        for (a = 0; a < atts.Count(); ++a)
                        {
                            const JsonValue& attObj = atts.At(a);
                            AttachmentInfo info;
                            info.filename = JsonString(attObj, "filename", "attachment");
                            info.url = JsonString(attObj, "url", "");
                            info.sizeStr = JsonString(attObj, "size", "");
                            msg.attachments.push_back(info);
                        }
                    }

                    const JsonValue& embedsArr = item.Get("embeds");
                    if (embedsArr.GetType() == JsonValue::Array)
                    {
                        int eIdx = 0;
                        for (eIdx = 0; eIdx < embedsArr.Count(); ++eIdx)
                        {
                            const JsonValue& eObj = embedsArr.At(eIdx);
                            EmbedInfo emb;
                            emb.title = JsonString(eObj, "title", "");
                            emb.description = JsonString(eObj, "description", "");
                            if (!emb.title.empty() || !emb.description.empty())
                                msg.embeds.push_back(emb);
                        }
                    }

                    const JsonValue& rxArr = item.Get("reactions");
                    if (rxArr.GetType() == JsonValue::Array)
                    {
                        int rIdx = 0;
                        for (rIdx = 0; rIdx < rxArr.Count(); ++rIdx)
                        {
                            const JsonValue& rObj = rxArr.At(rIdx);
                            int cnt = JsonInt(rObj, "count", 0);
                            if (cnt <= 0) continue;
                            const JsonValue& emojiObj = rObj.Get("emoji");
                            std::string eName = JsonString(emojiObj, "name", "");
                            std::string eId = JsonString(emojiObj, "id", "");
                            ReactionInfo rx;
                            rx.label = !eName.empty() ? eName : (!eId.empty() ? ("#" + eId) : "rx");
                            rx.count = cnt;
                            msg.reactions.push_back(rx);
                        }
                    }

                    const JsonValue& mList = item.Get("mentions");
                    if (mList.GetType() == JsonValue::Array)
                    {
                        int mIdx = 0;
                        for (mIdx = 0; mIdx < mList.Count(); ++mIdx)
                        {
                            const JsonValue& mObj = mList.At(mIdx);
                            MentionEntry me;
                            me.id = JsonString(mObj, "id", "");
                            me.displayName = JsonString(mObj, "global_name", "");
                            if (me.displayName.empty())
                                me.displayName = JsonString(mObj, "username", "");
                            if (!me.id.empty())
                                msg.mentions.push_back(me);
                        }
                    }

                    if (!msg.id.empty())
                        res->messages.push_back(msg);
                }
                res->ok = true;
            }
            else if (args->op == ASYNC_SEND)
            {
                api.Post(std::string("/channels/") + args->channelId + "/messages",
                         args->body);
                res->ok = true;
            }
            else if (args->op == ASYNC_EDIT)
            {
                api.Patch(std::string("/channels/") + args->channelId + "/messages/" +
                          args->messageId, args->body);
                res->ok = true;
            }
            else if (args->op == ASYNC_DELETE)
            {
                api.Delete(std::string("/channels/") + args->channelId + "/messages/" +
                           args->messageId);
                res->ok = true;
            }
        }
    }
    catch (const std::string& err)
    {
        res->error = err;
    }
    catch (...)
    {
        res->error = "Network error.";
    }

    delete args;
    if (MainWindow != 0 && IsWindow(MainWindow))
        PostMessage(MainWindow, WM_ASYNC_DONE, 0, (LPARAM)res);
    else
        delete res;
    return 0;
}

static void LaunchAsync(WorkerArgs* args, const char* statusMsg)
{
    if (NetBusy)
    {
        delete args;
        SetStatus("Busy...");
        return;
    }
    NetBusy = true;
    SetStatus(statusMsg);
    HANDLE hThread = CreateThread(0, 0, AsyncWorkerProc, args, 0, 0);
    if (hThread == 0)
    {
        NetBusy = false;
        delete args;
        SetStatus("Thread failed.");
        return;
    }
    CloseHandle(hThread);
}

static void HandleAsyncDone(AsyncJobResult* res)
{
    NetBusy = false;
    if (res == 0) return;

    if (!res->ok)
    {
        RefreshAfterWrite = false;
        bool resumeLogin = PendingLoginAfterUpdateCheck;
        PendingLoginAfterUpdateCheck = false;
        std::string errMsg = res->error.empty() ? "Error" : res->error;
        if (errMsg.find("501") != std::string::npos)
            errMsg = "501 Not Implemented (tlsp GET/HEAD/POST only)";
        SetStatus(errMsg);
        delete res;
        if (resumeLogin)
            ContinueLogin();
        return;
    }

    if (res->op == ASYNC_SEARCH_MEMBERS)
    {
        if (res->members.empty())
        {
            SetStatus("No matching members.");
        }
        else
        {
            size_t i = 0;
            for (i = 0; i < res->members.size() && i < 5; ++i)
            {
                std::string msg = "Insert @" + res->members[i].displayName + "?\r\n"
                                  "(No = next match)";
                TString wideMsg = Utf8ToWide(msg);
                if (ShowSystemDialog(wideMsg.c_str(), TEXT("Member Search"),
                                     MB_YESNO | MB_ICONQUESTION) == IDYES)
                {
                    InsertTextAtMessageCaret("<@" + res->members[i].id + ">");
                    break;
                }
            }
        }
        delete res;
        return;
    }

    if (res->op == ASYNC_CHECK_UPDATE)
    {
        bool resumeLogin = PendingLoginAfterUpdateCheck;
        PendingLoginAfterUpdateCheck = false;

        std::string currentVer = DISCOFI_APP_VERSION_A;
        bool sameVer = (currentVer == res->latestTag) ||
                       ("v" + currentVer == res->latestTag) ||
                       (currentVer == "v" + res->latestTag);

        if (sameVer)
        {
            std::string info = std::string("Current: ") + currentVer +
                             "\r\nLatest release: " + res->latestTag +
                             "\r\nYou are up to date.";
            SetStatus("Up to date (" + res->latestTag + ")");
            try
            {
                TString wideInfo = Utf8ToWide(info);
                ShowSystemDialog(wideInfo.c_str(), TEXT("Update Check"),
                                 MB_OK | MB_ICONINFORMATION);
            }
            catch (const std::string&) {}
            delete res;
            if (resumeLogin)
                ContinueLogin();
            return;
        }

        SetStatus("Update: " + res->latestTag);
        std::string assetName = res->exeAssetName.empty()
            ? "Discofi.exe" : res->exeAssetName;
        std::string promptText = std::string("Update available: ") +
                                 res->latestTag + " (current: " + currentVer +
                                 ")\r\nDownload " + assetName +
                                 " to the current app folder?";
        int answer = IDNO;
        try
        {
            TString widePrompt = Utf8ToWide(promptText);
            answer = ShowSystemDialog(widePrompt.c_str(), TEXT("Update Available"),
                                      MB_YESNO | MB_ICONQUESTION);
        }
        catch (const std::string&) {}

        if (answer == IDYES && !res->exeAssetUrl.empty())
        {
            std::string dlUrl = res->exeAssetUrl;
            std::string dlName = assetName;
            delete res;
            StartDownloadReleaseExe(dlUrl, dlName);
            return;
        }
        if (answer == IDYES && res->exeAssetUrl.empty())
        {
            ShowSystemDialog(
                TEXT("No .exe asset was found on this GitHub release."),
                TEXT("Download Update"), MB_OK | MB_ICONINFORMATION);
        }
        delete res;
        if (resumeLogin)
            ContinueLogin();
        return;
    }

    if (res->op == ASYNC_DOWNLOAD_UPDATE)
    {
        SetStatus("Saved: " + res->exeAssetName);
        std::string msg = "Downloaded to current folder:\r\n" +
                          res->downloadedPath;
        try
        {
            TString wideMsg = Utf8ToWide(msg);
            ShowSystemDialog(wideMsg.c_str(), TEXT("Update Downloaded"),
                             MB_OK | MB_ICONINFORMATION);
        }
        catch (const std::string&) {}
        delete res;
        return;
    }

    if (res->op == ASYNC_GUILDS)
    {
        UpdatingLists = true;
        Guilds = res->guilds;
        SendMessage(GuildList, CB_RESETCONTENT, 0, 0);
        size_t i = 0;
        for (i = 0; i < Guilds.size(); ++i)
            AddComboItem(GuildList, Guilds[i].name);
        if (!Guilds.empty())
        {
            SendMessage(GuildList, CB_SETCURSEL, 0, 0);
            SelectedGuild = 0;
        }
        UpdatingLists = false;
        delete res;
        if (!Guilds.empty())
            StartLoadChannels(0);
        else
            SetStatus("No servers.");
        return;
    }

    if (res->op == ASYNC_CHANNELS)
    {
        UpdatingLists = true;
        Channels = res->channels;
        Messages.clear();
        RowToMessageIndex.clear();
        LastSeenMessageId.erase();
        SelectedChannel = -1;
        SelectedMessageIdx = -1;
        HistoryPageOffset = 0;
        SendMessage(ChannelList, CB_RESETCONTENT, 0, 0);
        SendMessage(MessageList, LB_RESETCONTENT, 0, 0);
        size_t i = 0;
        for (i = 0; i < Channels.size(); ++i)
        {
            const Channel& ch = Channels[i];
            std::string lockPrefix = ch.canSend ? "" : "[LOCK] ";
            std::string label = lockPrefix + (ch.isDm
                ? ("[DM] " + ch.name)
                : (!ch.categoryName.empty()
                    ? ("[" + ch.categoryName + "] #" + ch.name)
                    : ("#" + ch.name)));
            AddComboItem(ChannelList, label);
        }
        if (!Channels.empty())
        {
            SendMessage(ChannelList, CB_SETCURSEL, 0, 0);
            SelectedChannel = 0;
        }
        UpdatingLists = false;
        UpdateSendControlsForSelectedChannel();
        delete res;
        if (SelectedChannel >= 0)
            StartLoadMessages("", "", true);
        else
            SetStatus("No channels.");
        return;
    }

    if (res->op == ASYNC_MESSAGES)
    {
        bool hadNotifyRequest = res->notifyOnNew;
        if (hadNotifyRequest && !res->messages.empty())
        {
            Message newest = res->messages.back();
            delete res;
            TriggerMessageNotification(newest);
            return;
        }
        if (hadNotifyRequest && res->messages.empty())
        {
            delete res;
            SetStatus("No new messages.");
            return;
        }

        Messages = res->messages;
        PopulateMessageList(res->selectNewest, res->focusMessageId);
        if (SelectedChannel >= 0 && (size_t)SelectedChannel < Channels.size() &&
            !Channels[SelectedChannel].canSend)
        {
            SetStatus("Read-only channel");
        }
        else if (res->focusMessageId.empty())
        {
            UpdateDefaultStatusLine();
        }
        delete res;
        return;
    }

    if (res->op == ASYNC_SEND || res->op == ASYNC_EDIT || res->op == ASYNC_DELETE)
    {
        if (res->op == ASYNC_SEND)
            SetWindowText(MessageEdit, TEXT(""));
        bool shouldRefresh = RefreshAfterWrite;
        RefreshAfterWrite = false;
        HistoryPageOffset = 0;
        delete res;
        if (shouldRefresh && SelectedChannel >= 0)
            StartLoadMessages("", "", true);
        else
            SetStatus("Done");
        return;
    }

    delete res;
}

static void StartSearchMembersForMention(const std::string& query)
{
    if (SelectedGuild < 0 || (size_t)SelectedGuild >= Guilds.size() ||
        Guilds[SelectedGuild].id == "@me")
        return;

    WorkerArgs* args = new WorkerArgs();
    args->op = ASYNC_SEARCH_MEMBERS;
    args->proxy = CurrentProxy;
    args->token = CurrentToken;
    args->guildId = Guilds[SelectedGuild].id;
    args->query = query;
    LaunchAsync(args, "Searching...");
}

static void StartCheckGitHubUpdates(bool continueLoginAfter)
{
    PendingLoginAfterUpdateCheck = continueLoginAfter;
    WorkerArgs* args = new WorkerArgs();
    args->op = ASYNC_CHECK_UPDATE;
    args->proxy = ResolveEffectiveProxy();
    LaunchAsync(args, "Checking...");
}

static void StartDownloadReleaseExe(const std::string& assetUrl,
                                     const std::string& assetName)
{
    WorkerArgs* args = new WorkerArgs();
    args->op = ASYNC_DOWNLOAD_UPDATE;
    args->proxy = ResolveEffectiveProxy();
    args->exeAssetUrl = assetUrl;
    args->exeAssetName = assetName;
    LaunchAsync(args, "Downloading...");
}

static void StartLoadGuilds()
{
    WorkerArgs* args = new WorkerArgs();
    args->op = ASYNC_GUILDS;
    args->proxy = CurrentProxy;
    args->token = CurrentToken;
    args->selectNewest = true;
    LaunchAsync(args, "Servers...");
}

static void StartLoadChannels(int guildIndex)
{
    if (guildIndex < 0 || (size_t)guildIndex >= Guilds.size()) return;
    SelectedGuild = guildIndex;
    Channels.clear();
    Messages.clear();
    RowToMessageIndex.clear();
    LastSeenMessageId.erase();
    SelectedChannel = -1;
    SelectedMessageIdx = -1;
    HistoryPageOffset = 0;
    SendMessage(ChannelList, CB_RESETCONTENT, 0, 0);
    SendMessage(MessageList, LB_RESETCONTENT, 0, 0);
    UpdateSendControlsForSelectedChannel();

    WorkerArgs* args = new WorkerArgs();
    args->op = ASYNC_CHANNELS;
    args->proxy = CurrentProxy;
    args->token = CurrentToken;
    args->guildId = Guilds[guildIndex].id;
    args->selectNewest = true;
    LaunchAsync(args, "Channels...");
}

static void StartLoadMessages(const std::string& paginationType,
                              const std::string& anchorId, bool selectNewest,
                              const std::string& focusMessageId,
                              bool notifyOnNew)
{
    if (SelectedChannel < 0 || (size_t)SelectedChannel >= Channels.size())
        return;
    int countLimit = MessageLoadCount;
    if (countLimit < 1) countLimit = 1;
    if (countLimit > 25) countLimit = 25;

    char limitBuf[32];
    sprintf(limitBuf, "/channels/%s/messages?limit=%d",
            Channels[SelectedChannel].id.c_str(), countLimit);
    std::string path(limitBuf);
    if (!paginationType.empty() && !anchorId.empty())
        path += "&" + paginationType + "=" + anchorId;

    WorkerArgs* args = new WorkerArgs();
    args->op = ASYNC_MESSAGES;
    args->proxy = CurrentProxy;
    args->token = CurrentToken;
    args->path = path;
    args->selectNewest = selectNewest;
    args->notifyOnNew = notifyOnNew;
    args->focusMessageId = focusMessageId;
    LaunchAsync(args, notifyOnNew ? "Checking new..." : "Loading...");
}

static void SendTypingIndicator()
{
    if (!CanSendInCurrentChannel(0)) return;
    DWORD now = GetTickCount();
    if (LastTypingTick != 0 && (now - LastTypingTick) < 10000)
        return;
    LastTypingTick = now;
    try
    {
        DiscordApi(CurrentProxy, CurrentToken).Post(
            std::string("/channels/") + Channels[SelectedChannel].id + "/typing",
            "{}");
    }
    catch (const std::string&) {}
}

static void PersistCurrentSettings()
{
    AppSettings s;
    s.checkUpdateBeforeLogin = CheckUpdateBeforeLogin;
    s.hasCheckUpdateBeforeLogin = true;
    s.dmPollIntervalMinutes = (DmPollIntervalMinutes == 10) ? 10 : 30;
    s.themeMode = ThemeMode;
    s.use12hTime = Use12hTime;
    s.autoSendTyping = AutoSendTyping;
    s.sendReplyPing = SendReplyPing;
    s.useMarkdown = UseMarkdown;
    s.messageLoadCount = (MessageLoadCount == 20) ? 20 : 12;
    s.checkUpdateBeforeLogin = CheckUpdateBeforeLogin;
    Storage::SaveSettings(s);
}

static void ToggleReplyPing()
{
    SendReplyPing = !SendReplyPing;
    PersistCurrentSettings();
    SetStatus(SendReplyPing ? "Reply ping ON" : "Reply ping OFF");
}

static void ToggleMarkdown()
{
    UseMarkdown = !UseMarkdown;
    PersistCurrentSettings();
    SetStatus(UseMarkdown ? "Markdown ON" : "Markdown OFF");
    if (InChatView && !Messages.empty())
        PopulateMessageList(false);
}

static void ShowPreferences()
{
    int themeAns = ShowSystemDialog(
        TEXT("Theme:\r\nYes = Dark, No = Black\r\n(Cancel keeps System)"),
        TEXT("Theme"),
        MB_YESNOCANCEL | MB_ICONQUESTION);
    if (themeAns == IDYES) ThemeMode = THEME_DARK;
    else if (themeAns == IDNO) ThemeMode = THEME_BLACK;
    else if (themeAns == IDCANCEL) ThemeMode = THEME_SYSTEM;

    RecreateUiResources();
    ForceFullScreenRedraw();

    int res = ShowSystemDialog(
        TEXT("Use 12-hour time?\r\n(Yes = 12h, No = 24h)"),
        TEXT("Preferences"),
        MB_YESNO | MB_ICONQUESTION);
    Use12hTime = (res == IDYES);

    res = ShowSystemDialog(
        TEXT("Play alert sound on new message check?"),
        TEXT("Preferences"),
        MB_YESNO | MB_ICONQUESTION);
    NotifySoundEnabled = (res == IDYES);

    res = ShowSystemDialog(
        TEXT("Send typing indicator on GPRS?"),
        TEXT("Preferences"),
        MB_YESNO | MB_ICONQUESTION);
    AutoSendTyping = (res == IDYES);

    UINT dmDefBtn = IsWm5OrLater() ? MB_DEFBUTTON1 : MB_DEFBUTTON2;
    res = ShowSystemDialog(
        TEXT("New DM check interval:\r\nYes = Every 10 min, No = Every 30 min"),
        TEXT("DM Check Interval"),
        MB_YESNO | dmDefBtn | MB_ICONQUESTION);
    DmPollIntervalMinutes = (res == IDYES) ? 10 : 30;
    ResetDmCheckTimer();

    res = ShowSystemDialog(
        TEXT("Messages to load per page:\r\nYes = 20, No = 12"),
        TEXT("Message Count"),
        MB_YESNO | MB_ICONQUESTION);
    MessageLoadCount = (res == IDYES) ? 20 : 12;

    UINT updDefBtn = IsWm5OrLater() ? MB_DEFBUTTON1 : MB_DEFBUTTON2;
    res = ShowSystemDialog(
        IsWm5OrLater()
            ? TEXT("Check for updates before signing in?\r\n(Default: Yes)")
            : TEXT("Check for updates before signing in?\r\n(Default: No)"),
        TEXT("Login Updates"),
        MB_YESNO | updDefBtn | MB_ICONQUESTION);
    CheckUpdateBeforeLogin = (res == IDYES);

    PersistCurrentSettings();

    const char* tLabel = (ThemeMode == THEME_BLACK) ? "Blk" :
                         (ThemeMode == THEME_DARK) ? "Drk" : "Sys";
    char buf[120];
    sprintf(buf, "%s | %s | %d msgs | UpdLogin:%s",
            tLabel, Use12hTime ? "12h" : "24h", MessageLoadCount,
            CheckUpdateBeforeLogin ? "Yes" : "No");
    SetStatus(buf);

    if (InChatView && SelectedChannel >= 0)
        StartLoadMessages("", "", true);
}

static void ShowAbout()
{
    DetectedOsInfo os = DetectDeviceOsInfo();
    char verBuf[160];
    sprintf(verBuf,
            "\r\nDetected OS: %s\r\nVersion: %lu.%lu (Build %lu)\r\nPlatform: %s",
            os.friendlyName.c_str(),
            (unsigned long)os.major,
            (unsigned long)os.minor,
            (unsigned long)os.build,
            os.platformType.c_str());

    std::string aboutUtf8 = std::string("Discofi Native ") + DISCOFI_APP_VERSION_A +
                           "\r\nBuilt: " __DATE__ +
                           "\r\nProxy HTTP mode" + verBuf;
    try
    {
        TString wideAbout = Utf8ToWide(aboutUtf8);
        ShowSystemDialog(wideAbout.c_str(), TEXT("About Discofi"),
                         MB_OK | MB_ICONINFORMATION);
    }
    catch (const std::string&)
    {
        ShowSystemDialog(TEXT("Discofi Native"),
                         TEXT("About Discofi"),
                         MB_OK | MB_ICONINFORMATION);
    }
}

static void ImportTokenFromFile()
{
    try
    {
        TString path(GetAppFolderFile("token.txt"));
        HANDLE file = CreateFile(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
                                 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
        if (file == INVALID_HANDLE_VALUE)
        {
            SetStatus("token.txt missing");
            ShowSystemDialog(
                TEXT("Place token next to Discofi.exe in token.txt."),
                TEXT("Import Token"), MB_OK | MB_ICONINFORMATION);
            return;
        }

        DWORD size = GetFileSize(file, 0);
        if (size == INVALID_FILE_SIZE || size > 4096)
        {
            CloseHandle(file);
            throw std::string("Invalid token.txt size.");
        }
        std::string raw(size, '\0');
        DWORD read = 0;
        BOOL ok = size == 0 || ::ReadFile(file, &raw[0], size, &read, 0);
        CloseHandle(file);
        if (!ok || read != size)
            throw std::string("Could not read token.txt.");

        std::string token = TrimAndCapToken(raw);
        if (token.empty())
            throw std::string("token.txt is empty.");

        TString wideToken(Utf8ToWide(token));
        SetWindowText(TokenEdit, wideToken.c_str());
        SetStatus("Token loaded");
    }
    catch (const std::string& error)
    {
        SetStatus(error);
    }
}

static std::string FormatApiLoginError(const std::string& rawError)
{
    if (rawError.empty())
        return "Unable to reach proxy or Discord API.";
    if (rawError.find("captcha") != std::string::npos ||
        rawError.find("CAPTCHA") != std::string::npos)
        return "CAPTCHA received from Discord.";
    return rawError;
}

static void ShowLoginError(const std::string& reason)
{
    PendingLoginAfterUpdateCheck = false;
    std::string formatted = FormatApiLoginError(reason);
    SetStatus("Fail: " + formatted);
    TString wideMsg(Utf8ToWide(formatted));
    ShowSystemDialog(wideMsg.c_str(), TEXT("Login Failed"),
                     MB_OK | MB_ICONERROR);
}

static std::string FetchLoggedInUserLabel(const JsonValue& me)
{
    std::string display = JsonString(me, "global_name", "");
    if (display.empty())
        display = JsonString(me, "username", "");
    if (display.empty())
        display = JsonString(me, "id", "");
    if (display.empty())
        display = "Account";
    return display;
}

static void ContinueLogin()
{
    try
    {
        SetStatus("Attempting sign in...");
        JsonValue me = DiscordApi(CurrentProxy, CurrentToken).Get("/users/@me");
        CurrentUserId = JsonString(me, "id", "");
        LoggedInUsername = FetchLoggedInUserLabel(me);
        HistoryPageOffset = 0;

        Storage::SaveProxy(CurrentProxy);
        Storage::SaveToken(CurrentToken);
        PersistCurrentSettings();
        ShowChat();
        LastSeenDmMessageId.erase();
        ResetDmCheckTimer();
        StartCheckNewDmsBackground();
        StartLoadGuilds();
    }
    catch (const std::string& error)
    {
        ShowLoginError(error);
    }
    catch (const char* error)
    {
        ShowLoginError(error ? std::string(error) : std::string("Login error."));
    }
    catch (...)
    {
        ShowLoginError("Unexpected login error.");
    }
}

static void Login()
{
    try
    {
        SetStatus("Attempting sign in...");

        CurrentProxy = TrimProxyUrl(WideToUtf8(ReadControl(ProxyEdit)));
        CurrentToken = TrimAndCapToken(WideToUtf8(ReadControl(TokenEdit)));
        if (CurrentProxy.empty())
            CurrentProxy = DefaultTlspProxy;

        if (CurrentToken.empty())
        {
            ShowLoginError("Enter a token or load token.txt.");
            return;
        }
        if (!HasValidTokenPrefix(CurrentToken))
        {
            ShowLoginError("Token format looks invalid.");
            return;
        }

        TString wideProxy(Utf8ToWide(CurrentProxy));
        TString wideToken(Utf8ToWide(CurrentToken));
        SetWindowText(ProxyEdit, wideProxy.c_str());
        SetWindowText(TokenEdit, wideToken.c_str());

        if (CheckUpdateBeforeLogin)
        {
            StartCheckGitHubUpdates(true);
            return;
        }

        ContinueLogin();
    }
    catch (const std::string& error)
    {
        ShowLoginError(error);
    }
    catch (const char* error)
    {
        ShowLoginError(error ? std::string(error) : std::string("Login error."));
    }
    catch (...)
    {
        ShowLoginError("Unexpected login error.");
    }
}

static void StartSendChatMessage(bool asReply)
{
    try
    {
        std::string blockReason;
        if (!CanSendInCurrentChannel(&blockReason))
        {
            SetStatus("Locked: " + blockReason);
            TString wideReason(Utf8ToWide(
                "Sending is disabled in this channel.\r\n" + blockReason));
            ShowSystemDialog(wideReason.c_str(), TEXT("Channel Locked"),
                             MB_OK | MB_ICONEXCLAMATION);
            return;
        }

        std::string content = ReadControlUtf8(MessageEdit);
        if (content.find_first_not_of(" \t\r\n") == std::string::npos) return;

        std::string body = "{\"content\":" + JsonValue::StringifyString(content);
        if (asReply)
        {
            if (SelectedMessageIdx < 0 ||
                (size_t)SelectedMessageIdx >= Messages.size())
                throw std::string("Select a message to reply to.");
            body += ",\"message_reference\":{\"message_id\":\"" +
                    Messages[SelectedMessageIdx].id + "\"}";
            if (!SendReplyPing)
                body += ",\"allowed_mentions\":{\"replied_user\":false}";
        }
        body += "}";

        if (AutoSendTyping)
            SendTypingIndicator();
        RefreshAfterWrite = true;
        WorkerArgs* args = new WorkerArgs();
        args->op = ASYNC_SEND;
        args->proxy = CurrentProxy;
        args->token = CurrentToken;
        args->channelId = Channels[SelectedChannel].id;
        args->body = body;
        LaunchAsync(args, "Sending...");
    }
    catch (const std::string& error) { SetStatus(error); }
}

static void StartEditMessage()
{
    try
    {
        std::string blockReason;
        if (!CanSendInCurrentChannel(&blockReason))
        {
            SetStatus("Locked: " + blockReason);
            return;
        }
        if (SelectedMessageIdx < 0 || (size_t)SelectedMessageIdx >= Messages.size())
            throw std::string("Select a message to edit.");
        if (!CurrentUserId.empty() &&
            Messages[SelectedMessageIdx].authorId != CurrentUserId)
            throw std::string("You can only edit your own messages.");
        std::string content = ReadControlUtf8(MessageEdit);
        if (content.empty()) throw std::string("Enter replacement text.");
        std::string body = "{\"content\":" + JsonValue::StringifyString(content) + "}";

        RefreshAfterWrite = true;
        WorkerArgs* args = new WorkerArgs();
        args->op = ASYNC_EDIT;
        args->proxy = CurrentProxy;
        args->token = CurrentToken;
        args->channelId = Channels[SelectedChannel].id;
        args->messageId = Messages[SelectedMessageIdx].id;
        args->body = body;
        LaunchAsync(args, "Editing...");
    }
    catch (const std::string& error) { SetStatus(error); }
}

static void StartDeleteMessage()
{
    try
    {
        if (SelectedChannel < 0 || (size_t)SelectedChannel >= Channels.size() ||
            SelectedMessageIdx < 0 || (size_t)SelectedMessageIdx >= Messages.size())
            throw std::string("Select a message to delete.");
        if (!CurrentUserId.empty() &&
            Messages[SelectedMessageIdx].authorId != CurrentUserId)
            throw std::string("You can only delete your own messages.");
        if (ShowSystemDialog(TEXT("Delete selected message?"),
                             TEXT("Discofi"), MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;

        RefreshAfterWrite = true;
        WorkerArgs* args = new WorkerArgs();
        args->op = ASYNC_DELETE;
        args->proxy = CurrentProxy;
        args->token = CurrentToken;
        args->channelId = Channels[SelectedChannel].id;
        args->messageId = Messages[SelectedMessageIdx].id;
        LaunchAsync(args, "Deleting...");
    }
    catch (const std::string& error) { SetStatus(error); }
}

static void Logout()
{
    if (ShowSystemDialog(TEXT("Clear saved token?"), TEXT("Discofi"),
                         MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    try
    {
        Storage::SaveToken("");
        CurrentToken = "";
        CurrentUserId = "";
        LoggedInUsername = "";
        LastSeenMessageId.erase();
        KillTimer(MainWindow, ID_TIMER_DM_CHECK);
        HistoryPageOffset = 0;
        Messages.clear();
        RowToMessageIndex.clear();
        Channels.clear();
        Guilds.clear();
        SelectedChannel = -1;
        SelectedMessageIdx = -1;
        SetWindowText(TokenEdit, TEXT(""));
        ShowLogin();
    }
    catch (const std::string& error) { SetStatus(error); }
}

static void PromptQuit()
{
    if (QuittingPrompt) return;
    QuittingPrompt = true;
    int answer = ShowSystemDialog(TEXT("Quit Discofi?"), TEXT("Discofi"),
                                  MB_YESNO | MB_ICONQUESTION);
    QuittingPrompt = false;
    if (answer == IDYES)
    {
        CloseActiveMenu();
        CleanupSmartphoneSoftkeys(MainWindow);
        DestroyWindow(MainWindow);
    }
}

static void Layout(HWND window)
{
    if (window == 0 || !IsWindow(window)) return;
    RECT client;
    GetClientRect(window, &client);
    int width = client.right - client.left;
    int height = client.bottom - client.top;
    if (width < 20 || height < 20) return;

    int margin = 2;
    int innerW = width - margin * 2;
    if (innerW < 12) innerW = 12;

    if (!InChatView)
    {
        int labelH = 14;
        int editH = 18;
        int btnH = 20;
        int btnW = (innerW - 2) / 2;
        int y = 2;

        MoveWindow(ProxyLabel, margin, y, innerW, labelH, TRUE);
        y += labelH + 2;
        MoveWindow(ProxyEdit, margin, y, innerW, editH, TRUE);
        y += editH + 3;
        MoveWindow(TokenLabel, margin, y, innerW, labelH, TRUE);
        y += labelH + 2;
        MoveWindow(TokenEdit, margin, y, innerW, editH, TRUE);
        y += editH + 4;
        MoveWindow(ImportTokenButton, margin, y, btnW, btnH, TRUE);
        MoveWindow(LoginButton, margin + btnW + 2, y,
                   innerW - btnW - 2, btnH, TRUE);
        y += btnH + 3;
        int statusH = height - y - 2;
        if (statusH < 0) statusH = 0;
        MoveWindow(StatusText, margin, y, innerW, statusH, TRUE);
        return;
    }

    int comboH = 18;
    int dropH = 110;
    int statusH = 14;
    int btnH = 20;
    int editH = 18;
    int gap = 2;

    int y = 1;
    MoveWindow(GuildList, margin, y, innerW, comboH + dropH, TRUE);
    y += comboH + gap;
    MoveWindow(ChannelList, margin, y, innerW, comboH + dropH, TRUE);
    y += comboH + gap;
    MoveWindow(StatusText, margin, y, innerW, statusH, TRUE);
    y += statusH + gap;

    int bottomBarH = editH + btnH + gap * 2;
    int editY = height - bottomBarH - gap;
    if (editY < y + 8) editY = y + 8;

    int msgTop = y;
    int msgH = editY - gap - msgTop;
    if (msgH < 0) msgH = 0;

    MoveWindow(MessageList, margin, msgTop, innerW, msgH, TRUE);
    MoveWindow(MessageEdit, margin, editY, innerW, editH, TRUE);

    int rowY = editY + editH + gap;
    int quarterW = (innerW - gap * 3) / 4;
    if (quarterW < 8) quarterW = 8;
    MoveWindow(SendButton, margin, rowY, quarterW, btnH, TRUE);
    MoveWindow(ReplyButton, margin + quarterW + gap, rowY, quarterW, btnH, TRUE);
    MoveWindow(EditButton, margin + (quarterW + gap) * 2, rowY, quarterW, btnH, TRUE);
    MoveWindow(DeleteButton, margin + (quarterW + gap) * 3, rowY,
               innerW - (quarterW + gap) * 3, btnH, TRUE);
}

static void AttachButtonSubclass(HWND btn)
{
    if (btn == 0) return;
    WNDPROC prev = (WNDPROC)SetWindowLong(btn, GWL_WNDPROC,
                                          (LONG)ButtonSubclassProc);
    if (OrigButtonProc == 0 && prev != 0 && prev != ButtonSubclassProc)
        OrigButtonProc = prev;
}

static void CreateControls(HWND window)
{
    AppSettings saved = Storage::LoadSettings();
    CheckUpdateBeforeLogin = saved.hasCheckUpdateBeforeLogin
        ? saved.checkUpdateBeforeLogin
        : GetDefaultCheckUpdateBeforeLogin();
    DmPollIntervalMinutes = (saved.dmPollIntervalMinutes == 10 || saved.dmPollIntervalMinutes == 30)
        ? saved.dmPollIntervalMinutes
        : GetDefaultDmPollIntervalMinutes();
    ThemeMode = saved.themeMode;
    Use12hTime = saved.use12hTime;
    AutoSendTyping = saved.autoSendTyping;
    SendReplyPing = saved.sendReplyPing;
    UseMarkdown = saved.useMarkdown;
    MessageLoadCount = (saved.messageLoadCount == 20) ? 20 : 12;
    DmPollIntervalMinutes = GetDefaultDmPollIntervalMinutes();
    CheckUpdateBeforeLogin = saved.checkUpdateBeforeLogin;
    RecreateUiResources();

    ProxyLabel = AddControl(TEXT("STATIC"), TEXT("Proxy (127.0.0.1:80)"),
                            SS_LEFT, ID_PROXY_LABEL, window);
    ProxyEdit = AddControl(TEXT("EDIT"), TEXT(""), WS_BORDER | ES_AUTOHSCROLL |
                           WS_TABSTOP, ID_PROXY, window);
    TokenLabel = AddControl(TEXT("STATIC"), TEXT("User Token"), SS_LEFT,
                            ID_TOKEN_LABEL, window);
    TokenEdit = AddControl(TEXT("EDIT"), TEXT(""), WS_BORDER | ES_AUTOHSCROLL |
                           ES_PASSWORD | WS_TABSTOP, ID_TOKEN, window);
    ImportTokenButton = AddControl(TEXT("BUTTON"), TEXT("token.txt"),
                                   BS_OWNERDRAW | WS_TABSTOP,
                                   ID_IMPORT_TOKEN, window);
    LoginButton = AddControl(TEXT("BUTTON"), TEXT("Sign In"),
                           BS_OWNERDRAW | WS_TABSTOP, ID_LOGIN, window);
    StatusText = AddControl(TEXT("STATIC"), TEXT(""), SS_LEFT, ID_STATUS, window);
    GuildList = AddControl(TEXT("COMBOBOX"), TEXT(""), CBS_DROPDOWNLIST |
                          WS_VSCROLL | WS_TABSTOP, ID_GUILDS, window);
    ChannelList = AddControl(TEXT("COMBOBOX"), TEXT(""), CBS_DROPDOWNLIST |
                            WS_VSCROLL | WS_TABSTOP, ID_CHANNELS, window);
    OlderButton = AddControl(TEXT("BUTTON"), TEXT("Older"),
                           BS_PUSHBUTTON | WS_TABSTOP, ID_OLDER, window);
    MessageList = AddControl(TEXT("LISTBOX"), TEXT(""),
                           LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP,
                           ID_MESSAGES, window);
    MessageEdit = AddControl(TEXT("EDIT"), TEXT(""), WS_BORDER |
                            ES_AUTOHSCROLL | WS_TABSTOP, ID_MESSAGE, window);
    NewerButton = AddControl(TEXT("BUTTON"), TEXT("Newer"), BS_PUSHBUTTON,
                            ID_NEWER, window);
    RefreshButton = AddControl(TEXT("BUTTON"), TEXT("Refresh"), BS_PUSHBUTTON |
                              WS_TABSTOP, ID_REFRESH, window);
    TypingButton = AddControl(TEXT("BUTTON"), TEXT("Typ"), BS_PUSHBUTTON,
                              ID_TYPING, window);
    SendButton = AddControl(TEXT("BUTTON"), TEXT("Send"), BS_OWNERDRAW |
                           WS_TABSTOP, ID_SEND, window);
    ReplyButton = AddControl(TEXT("BUTTON"), TEXT("Reply"), BS_OWNERDRAW |
                            WS_TABSTOP, ID_REPLY, window);
    PingButton = AddControl(TEXT("BUTTON"), TEXT("P:On"), BS_PUSHBUTTON,
                           ID_PING, window);
    EditButton = AddControl(TEXT("BUTTON"), TEXT("Edit"), BS_OWNERDRAW |
                           WS_TABSTOP, ID_EDIT, window);
    DeleteButton = AddControl(TEXT("BUTTON"), TEXT("Del"), BS_OWNERDRAW |
                             WS_TABSTOP, ID_DELETE, window);
    LogoutButton = AddControl(TEXT("BUTTON"), TEXT("Out"), BS_PUSHBUTTON,
                             ID_LOGOUT, window);

    ApplyFontsToControls();

    AttachButtonSubclass(ImportTokenButton);
    AttachButtonSubclass(LoginButton);
    AttachButtonSubclass(SendButton);
    AttachButtonSubclass(ReplyButton);
    AttachButtonSubclass(EditButton);
    AttachButtonSubclass(DeleteButton);

    OrigProxyEditProc = (WNDPROC)SetWindowLong(ProxyEdit, GWL_WNDPROC,
                                               (LONG)EditSubclassProc);
    OrigTokenEditProc = (WNDPROC)SetWindowLong(TokenEdit, GWL_WNDPROC,
                                               (LONG)EditSubclassProc);
    OrigMessageEditProc = (WNDPROC)SetWindowLong(MessageEdit, GWL_WNDPROC,
                                                 (LONG)EditSubclassProc);

    OrigGuildListProc = (WNDPROC)SetWindowLong(GuildList, GWL_WNDPROC,
                                               (LONG)ListSubclassProc);
    OrigChannelListProc = (WNDPROC)SetWindowLong(ChannelList, GWL_WNDPROC,
                                                 (LONG)ListSubclassProc);
    OrigMessageListProc = (WNDPROC)SetWindowLong(MessageList, GWL_WNDPROC,
                                                 (LONG)ListSubclassProc);

    std::string loadedProxy = Storage::LoadProxy();
    if (loadedProxy.empty()) loadedProxy = DefaultTlspProxy;
    CurrentProxy = loadedProxy;

    TString proxy(Utf8ToWide(CurrentProxy));
    TString token(Utf8ToWide(Storage::LoadToken()));
    SetWindowText(ProxyEdit, proxy.c_str());
    SetWindowText(TokenEdit, token.c_str());
    Layout(window);
    ShowLogin();
}

static LRESULT CALLBACK WindowProcedure(HWND window, UINT message,
                                        WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        MainWindow = window;
        RecreateUiResources();
        HideCloseButton(window);
        EnsureTaskbarVisible(window);
        SetupSmartphoneSoftkeys(window);
        try { CreateControls(window); }
        catch (const std::string& error)
        {
            CleanupSmartphoneSoftkeys(window);
            DestroyUiResources();
            TString errWide(Utf8ToWide(error));
            ShowSystemDialog(errWide.c_str(), TEXT("Discofi"),
                             MB_OK | MB_ICONERROR);
            return -1;
        }
        return 0;

    case WM_ASYNC_DONE:
        HandleAsyncDone((AsyncJobResult*)lParam);
        return 0;

    case WM_TIMER:
      if (wParam == ID_TIMER_DM_CHECK)
      {
          StartCheckNewDmsBackground();
          return 0;
      }
      break;

    case WM_DM_CHECK_DONE:
        HandleDmCheckDone((DmCheckResult*)lParam);
        return 0;

    case WM_DRAWITEM:
        if (wParam == ID_IMPORT_TOKEN || wParam == ID_LOGIN ||
            wParam == ID_SEND || wParam == ID_REPLY ||
            wParam == ID_EDIT || wParam == ID_DELETE)
        {
            DrawActionButton((const DRAWITEMSTRUCT*)lParam);
            return TRUE;
        }
        break;

    case WM_SYSCOLORCHANGE:
        RecreateUiResources();
        ForceFullScreenRedraw();
        return 0;

    case WM_CTLCOLORSTATIC:
        {
            HDC hdc = (HDC)wParam;
            COLORREF bg = GetSurfaceColor();
            COLORREF fg = EnsureContrastingFg(GetFgColor(), bg);
            SetTextColor(hdc, fg);
            SetBkColor(hdc, bg);
            return (LRESULT)FaceBrush;
        }

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        {
            HDC hdc = (HDC)wParam;
            COLORREF bg = GetBgColor();
            COLORREF fg = EnsureContrastingFg(GetFgColor(), bg);
            SetTextColor(hdc, fg);
            SetBkColor(hdc, bg);
            return (LRESULT)WindowBrush;
        }

    case WM_CTLCOLORBTN:
        {
            HDC hdc = (HDC)wParam;
            COLORREF bg = GetSurfaceColor();
            COLORREF fg = (ThemeMode == THEME_SYSTEM)
                ? GetSysColor(COLOR_BTNTEXT) : GetFgColor();
            SetTextColor(hdc, EnsureContrastingFg(fg, bg));
            SetBkColor(hdc, bg);
            return (LRESULT)FaceBrush;
        }

    case WM_ACTIVATE:
        if (LOWORD(wParam) != WA_INACTIVE)
        {
            HideCloseButton(window);
            SetSoftkeyOverrides(window, true);
            ForceFullScreenRedraw();
        }
        else
        {
            CloseActiveMenu();
            SetSoftkeyOverrides(window, false);
        }
        break;

    case WM_SIZE:
        if (ProxyEdit != 0)
        {
            Layout(window);
            if (InChatView && !Messages.empty())
            {
                int newW = GetMessageListInnerWidth(MessageList);
                if (newW != LastWrappedWidth)
                    PopulateMessageList(false);
            }
        }
        return 0;

    case WM_HOTKEY:
        if (RunCommandId((int)wParam))
            return 0;
        if (InterceptSoftkey((WPARAM)LOWORD(lParam)) ||
            InterceptSoftkey((WPARAM)HIWORD(lParam)))
            return 0;
        break;

    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (HandleSmartphoneKeyDown(wParam))
            return 0;
        break;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDCANCEL)
            return 0;
        if (RunCommandId((int)LOWORD(wParam)))
            return 0;
        if (!UpdatingLists &&
            (HIWORD(wParam) == CBN_SELCHANGE || HIWORD(wParam) == CBN_SELENDOK))
        {
            if (LOWORD(wParam) == ID_GUILDS)
                StartLoadChannels((int)SendMessage(GuildList, CB_GETCURSEL, 0, 0));
            else if (LOWORD(wParam) == ID_CHANNELS)
                OnChannelSelectionChanged();
            return 0;
        }
        if (LOWORD(wParam) == ID_MESSAGES)
        {
            if (HIWORD(wParam) == LBN_SELCHANGE || HIWORD(wParam) == LBN_SETFOCUS)
            {
                int selRow = (int)SendMessage(MessageList, LB_GETCURSEL, 0, 0);
                if (selRow >= 0 && (size_t)selRow < RowToMessageIndex.size())
                    SelectedMessageIdx = RowToMessageIndex[selRow];
                return 0;
            }
        }
        return 0;

    case WM_DESTROY:
        KillTimer(window, ID_TIMER_DM_CHECK);
        CloseActiveMenu();
        CleanupSmartphoneSoftkeys(window);
        DestroyUiResources();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(window, message, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPTSTR, int showCommand)
{
    AppInstance = instance;

    HANDLE hInstanceMutex = CreateMutex(0, FALSE, TEXT("DiscofiNativeSingleInstanceMutex"));
    if (hInstanceMutex != 0 && GetLastError() == ERROR_ALREADY_EXISTS)
    {
        HWND existing = FindWindow(WindowClassName, 0);
        if (existing != 0 && IsWindow(existing))
        {
            ShowWindow(existing, SW_SHOW);
            SetForegroundWindow((HWND)(((DWORD)existing) | 0x01));
        }
        CloseHandle(hInstanceMutex);
        return 0;
    }

    WNDCLASS windowClass;
    ZeroMemory(&windowClass, sizeof(windowClass));
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = WindowProcedure;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursor(0, IDC_ARROW);
    windowClass.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    windowClass.lpszClassName = WindowClassName;
    if (!RegisterClass(&windowClass))
    {
        if (hInstanceMutex != 0) CloseHandle(hInstanceMutex);
        return 1;
    }

    RECT workArea;
    if (!SystemParametersInfo(SPI_GETWORKAREA, 0, &workArea, 0))
    {
        workArea.left = 0;
        workArea.top = 0;
        workArea.right = GetSystemMetrics(SM_CXSCREEN);
        workArea.bottom = GetSystemMetrics(SM_CYSCREEN);
    }

    int x = workArea.left;
    int y = workArea.top;
    int width = workArea.right - workArea.left;
    int height = workArea.bottom - workArea.top;

    HWND window = CreateWindow(WindowClassName, TEXT("Discofi Native"),
                               WS_VISIBLE,
                               x, y, width, height, 0, 0, instance, 0);
    if (window == 0)
    {
        if (hInstanceMutex != 0) CloseHandle(hInstanceMutex);
        return 1;
    }
    ShowWindow(window, showCommand);
    UpdateWindow(window);

    MSG message;
    while (GetMessage(&message, 0, 0, 0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessage(&message);
    }

    if (hInstanceMutex != 0)
        CloseHandle(hInstanceMutex);
    return (int)message.wParam;
}
