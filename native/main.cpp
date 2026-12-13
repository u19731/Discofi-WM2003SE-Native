#include <windows.h>
#include <aygshell.h>
#include <commctrl.h>
#include <tchar.h>
#include <stdio.h>
#include <string>
#include <vector>

#if defined(_WIN32_WCE)
#include <typeinfo>

type_info::~type_info() {}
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

#include "DiscordApi.hpp"
#include "Storage.hpp"

typedef std::basic_string<TCHAR> TString;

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
};

struct Message
{
    std::string id;
    std::string author;
    std::string content;
    std::string replyToId;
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
    ID_MENU_LOGOUT = 404
};

static const TCHAR* WindowClassName = TEXT("DiscofiNativeWindow");
static const char* DefaultTlspProxy = "http://127.0.0.1:80";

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
static bool SendReplyPing = true;
static bool Use12hTime = false;
static int MessageLoadCount = 20;
static bool AutoSendTyping = true;
static DWORD LastTypingTick = 0;
static std::string CurrentToken;
static std::string CurrentProxy = DefaultTlspProxy;
static std::string LoggedInUsername;
static std::vector<Guild> Guilds;
static std::vector<Channel> Channels;
static std::vector<Message> Messages;
static int SelectedChannel = -1;

static void Layout(HWND window);
static void LoadGuilds();
static void LoadMessages(const std::string& paginationType,
                         const std::string& anchorId, bool selectNewest);
static void ImportTokenFromFile();
static void Login();
static void SendChatMessage(bool asReply);
static void EditMessage();
static void DeleteMessage();
static void SendTypingIndicator();
static void ToggleReplyPing();
static void ShowPreferences();
static void ShowAbout();
static void Logout();
static void PromptQuit();
static void UpdateSoftkeys();
static void ForceFullScreenRedraw();
static void UpdateButtonCursorHighlight(HWND focused);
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

static void RecreateSystemBrushes()
{
    if (WindowBrush != 0) { DeleteObject(WindowBrush); WindowBrush = 0; }
    if (FaceBrush != 0) { DeleteObject(FaceBrush); FaceBrush = 0; }
    WindowBrush = CreateSolidBrush(GetSysColor(COLOR_WINDOW));
    FaceBrush = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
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
    if (count <= 0) throw std::string("Could not decode UTF-8 text.");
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

static unsigned __int64 ParseSnowflake(const std::string& idStr)
{
    unsigned __int64 value = 0;
    size_t i = 0;
    for (i = 0; i < idStr.size(); ++i)
    {
        char c = idStr[i];
        if (c < '0' || c > '9') return 0;
        value = value * 10 + (unsigned __int64)(c - '0');
    }
    return value;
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
    int length = GetWindowTextLength(control);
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
    if (StatusText != 0)
    {
        TString wide(Utf8ToWide(value));
        SetWindowText(StatusText, wide.c_str());
        InvalidateRect(StatusText, 0, TRUE);
        UpdateWindow(StatusText);
    }
}

static void UpdateButtonCursorHighlight(HWND focused)
{
    if (ImportTokenButton != 0)
    {
        SetWindowText(ImportTokenButton,
                      focused == ImportTokenButton ? TEXT("[File]") : TEXT("File"));
        InvalidateRect(ImportTokenButton, 0, TRUE);
    }
    if (LoginButton != 0)
    {
        SetWindowText(LoginButton,
                      focused == LoginButton ? TEXT("[Login]") : TEXT("Login"));
        InvalidateRect(LoginButton, 0, TRUE);
    }
    if (!InChatView && StatusText != 0)
    {
        if (focused == ImportTokenButton)
            SetStatus("Cursor: [File] (load token.txt)");
        else if (focused == LoginButton)
            SetStatus("Cursor: [Login] (connect via TLSP)");
    }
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

static void OnLeftSoftkey()
{
    SetStatus("Exit pressed...");
    PromptQuit();
}

static void OnRightSoftkey()
{
    if (MainWindow == 0 || MenuOpen) return;
    HMENU menu = CreatePopupMenu();
    if (menu == 0) return;

    AppendMenu(menu, MF_STRING, ID_MENU_PREFS, TEXT("Preferences"));
    AppendMenu(menu, MF_STRING, ID_MENU_ABOUT, TEXT("About"));
    if (InChatView)
    {
        AppendMenu(menu, MF_SEPARATOR, 0, 0);
        AppendMenu(menu, MF_STRING, ID_MENU_REFRESH, TEXT("Refresh"));
        AppendMenu(menu, MF_STRING, ID_MENU_LOGOUT, TEXT("Logout"));
    }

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
    SetStatus("Menu open...");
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
        if (SelectedChannel >= 0) LoadMessages("", "", true);
        else LoadGuilds();
        return true;
    case ID_MENU_LOGOUT:
        MenuOpen = false;
        Logout();
        return true;
    case ID_LOGIN:
        SetStatus("Login pressed...");
        Login();
        return true;
    case ID_IMPORT_TOKEN:
        SetStatus("File pressed...");
        ImportTokenFromFile();
        return true;
    case ID_OLDER:
        SetStatus("Old pressed...");
        if (!Messages.empty())
            LoadMessages("before", Messages.front().id, false);
        else
            SetStatus("No older messages.");
        return true;
    case ID_NEWER:
        SetStatus("New pressed...");
        if (!Messages.empty())
            LoadMessages("after", Messages.back().id, true);
        else
            SetStatus("No newer messages.");
        return true;
    case ID_REFRESH:
        SetStatus("Ref pressed...");
        if (SelectedChannel >= 0) LoadMessages("", "", true);
        else LoadGuilds();
        return true;
    case ID_TYPING:
        SetStatus("Typ pressed...");
        SendTypingIndicator();
        SetStatus("Typing sent.");
        return true;
    case ID_SEND:
        SetStatus("Send pressed...");
        SendChatMessage(false);
        return true;
    case ID_REPLY:
        SetStatus("Rpl pressed...");
        SendChatMessage(true);
        return true;
    case ID_PING:
        SetStatus("Ping pressed...");
        ToggleReplyPing();
        return true;
    case ID_EDIT:
        SetStatus("Edit pressed...");
        EditMessage();
        return true;
    case ID_DELETE:
        SetStatus("Del pressed...");
        DeleteMessage();
        return true;
    case ID_LOGOUT:
        SetStatus("Out pressed...");
        Logout();
        return true;
    default:
        return false;
    }
}

static LRESULT CALLBACK ButtonSubclassProc(HWND hwnd, UINT msg,
                                           WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_SETFOCUS)
    {
        UpdateButtonCursorHighlight(hwnd);
    }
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
    if ((msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) && InterceptSoftkey(wParam))
        return 0;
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
    if (msg == WM_SETFOCUS)
    {
        UpdateButtonCursorHighlight(hwnd);
    }
    if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN)
    {
        if (InterceptSoftkey(wParam))
            return 0;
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
        {
            if (hwnd == ProxyEdit || hwnd == TokenEdit)
            {
                SetStatus("Login pressed...");
                Login();
                return 0;
            }
            if (hwnd == MessageEdit)
            {
                SetStatus("Send pressed...");
                SendChatMessage(false);
                return 0;
            }
        }
    }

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

static void SetMenuBarButtonLabel(HWND menuBar, int index, int cmdId,
                                  const TCHAR* text)
{
    if (menuBar == 0) return;

    TBBUTTON tb;
    ZeroMemory(&tb, sizeof(tb));
    tb.iBitmap = I_IMAGENONE;
    tb.idCommand = cmdId;
    tb.fsState = TBSTATE_ENABLED;
    tb.fsStyle = TBSTYLE_BUTTON | TBSTYLE_AUTOSIZE;
    tb.iString = (INT_PTR)text;
    SendMessage(menuBar, TB_INSERTBUTTON, (WPARAM)index, (LPARAM)&tb);

    TBBUTTONINFO tbi;
    ZeroMemory(&tbi, sizeof(tbi));
    tbi.cbSize = sizeof(tbi);
    tbi.dwMask = TBIF_TEXT;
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
            SetMenuBarButtonLabel(MenuBarHwnd, 0, ID_SOFT_LEFT, TEXT("Exit"));
            SetMenuBarButtonLabel(MenuBarHwnd, 1, ID_SOFT_RIGHT, TEXT("Menu"));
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
        TBBUTTONINFO tbi;
        ZeroMemory(&tbi, sizeof(tbi));
        tbi.cbSize = sizeof(tbi);
        tbi.dwMask = TBIF_TEXT;
        tbi.pszText = (LPTSTR)TEXT("Exit");
        SendMessage(MenuBarHwnd, TB_SETBUTTONINFO, (WPARAM)ID_SOFT_LEFT,
                    (LPARAM)&tbi);
        tbi.pszText = (LPTSTR)TEXT("Menu");
        SendMessage(MenuBarHwnd, TB_SETBUTTONINFO, (WPARAM)ID_SOFT_RIGHT,
                    (LPARAM)&tbi);

        ShowWindow(MenuBarHwnd, SW_SHOW);
        InvalidateRect(MenuBarHwnd, 0, TRUE);
        UpdateWindow(MenuBarHwnd);
    }
}

static void ForceFullScreenRedraw()
{
    if (MainWindow == 0 || !IsWindow(MainWindow)) return;
    EnsureTaskbarVisible(MainWindow);
    Layout(MainWindow);
    UpdateSoftkeys();
    RedrawWindow(MainWindow, 0, 0,
                 RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

static void BuildFocusOrder(std::vector<HWND>& out)
{
    out.clear();
    HWND candidates[14];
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
        candidates[count++] = OlderButton;
        candidates[count++] = NewerButton;
        candidates[count++] = RefreshButton;
        candidates[count++] = TypingButton;
        candidates[count++] = SendButton;
        candidates[count++] = ReplyButton;
        candidates[count++] = PingButton;
        candidates[count++] = EditButton;
        candidates[count++] = DeleteButton;
        candidates[count++] = LogoutButton;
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
    UpdateButtonCursorHighlight(order[nextIdx]);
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

    if (key == VK_RETURN || key == VK_SPACE)
    {
        if (IsButtonControl(focused))
        {
            int ctrlId = GetDlgCtrlID(focused);
            if (!RunCommandId(ctrlId))
                SendMessage(focused, BM_CLICK, 0, 0);
            return true;
        }
        if (key == VK_RETURN && (focused == ProxyEdit || focused == TokenEdit))
        {
            SetStatus("Login pressed...");
            Login();
            return true;
        }
        if (key == VK_RETURN && focused == MessageEdit)
        {
            SetStatus("Send pressed...");
            SendChatMessage(false);
            return true;
        }
        if (key == VK_RETURN && focused == MessageList)
        {
            if (MessageEdit && IsWindowVisible(MessageEdit))
                SetFocus(MessageEdit);
            return true;
        }
    }

    if (key == VK_UP)
    {
        if (focused == MessageList)
        {
            int count = (int)SendMessage(MessageList, LB_GETCOUNT, 0, 0);
            int cur = (int)SendMessage(MessageList, LB_GETCURSEL, 0, 0);
            if (count > 0 && cur != LB_ERR && cur > 0)
            {
                SendMessage(MessageList, LB_SETCURSEL, cur - 1, 0);
                return true;
            }
        }
        CycleFocus(TRUE);
        return true;
    }

    if (key == VK_DOWN)
    {
        if (focused == MessageList)
        {
            int count = (int)SendMessage(MessageList, LB_GETCOUNT, 0, 0);
            int cur = (int)SendMessage(MessageList, LB_GETCURSEL, 0, 0);
            if (count > 0 && cur != LB_ERR && cur + 1 < count)
            {
                SendMessage(MessageList, LB_SETCURSEL, cur + 1, 0);
                return true;
            }
        }
        CycleFocus(FALSE);
        return true;
    }

    if (!IsEditControl(focused))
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

    char buf[32];
    sprintf(buf, "Key 0x%X", (unsigned int)key);
    SetStatus(buf);
    return false;
}

static void ShowLogin()
{
    InChatView = false;
    Layout(MainWindow);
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

    UpdateSoftkeys();
    UpdateButtonCursorHighlight(ProxyEdit);
    SetStatus("TLSP: 127.0.0.1:80 | File / Login / Menu");
    if (ProxyEdit) SetFocus(ProxyEdit);
}

static void ShowChat()
{
    InChatView = true;
    Layout(MainWindow);
    ShowWindow(ProxyLabel, SW_HIDE);
    ShowWindow(ProxyEdit, SW_HIDE);
    ShowWindow(TokenLabel, SW_HIDE);
    ShowWindow(TokenEdit, SW_HIDE);
    ShowWindow(ImportTokenButton, SW_HIDE);
    ShowWindow(LoginButton, SW_HIDE);

    ShowWindow(GuildList, SW_SHOW);
    ShowWindow(ChannelList, SW_SHOW);
    ShowWindow(MessageList, SW_SHOW);
    ShowWindow(MessageEdit, SW_SHOW);
    ShowWindow(OlderButton, SW_SHOW);
    ShowWindow(NewerButton, SW_SHOW);
    ShowWindow(RefreshButton, SW_SHOW);
    ShowWindow(TypingButton, SW_SHOW);
    ShowWindow(SendButton, SW_SHOW);
    ShowWindow(ReplyButton, SW_SHOW);
    ShowWindow(PingButton, SW_SHOW);
    ShowWindow(EditButton, SW_SHOW);
    ShowWindow(DeleteButton, SW_SHOW);
    ShowWindow(LogoutButton, SW_SHOW);

    UpdateSoftkeys();
    if (!LoggedInUsername.empty())
        SetStatus("Logged in as " + LoggedInUsername + "...");
    else
        SetStatus("Loading servers...");
    if (GuildList) SetFocus(GuildList);
}

static void AddComboItem(HWND combo, const std::string& value)
{
    TString wide(Utf8ToWide(value));
    SendMessage(combo, CB_ADDSTRING, 0, (LPARAM)wide.c_str());
}

static void AddListItem(HWND list, const std::string& value)
{
    TString wide(Utf8ToWide(value));
    SendMessage(list, LB_ADDSTRING, 0, (LPARAM)wide.c_str());
}

static std::string JsonString(const JsonValue& object, const char* field,
                              const std::string& fallback)
{
    const JsonValue& value = object.Get(field);
    return value.GetType() == JsonValue::String ||
           value.GetType() == JsonValue::Number ? value.AsString() : fallback;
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

static void LoadChannels(int guildIndex)
{
    try
    {
        if (guildIndex < 0 || (size_t)guildIndex >= Guilds.size()) return;
        const Guild& guild = Guilds[guildIndex];
        Channels.clear();
        Messages.clear();
        SelectedChannel = -1;
        SendMessage(ChannelList, CB_RESETCONTENT, 0, 0);
        SendMessage(MessageList, LB_RESETCONTENT, 0, 0);
        SetStatus("Loading channels...");

        JsonValue list = guild.id == "@me"
            ? DiscordApi(CurrentProxy, CurrentToken).Get("/users/@me/channels")
            : DiscordApi(CurrentProxy, CurrentToken).Get(
                std::string("/guilds/") + guild.id + "/channels");

        std::vector<std::pair<std::string, std::string> > categories;
        int i = 0;
        for (i = 0; i < list.Count(); ++i)
        {
            const JsonValue& item = list.At(i);
            std::string type = JsonString(item, "type", "");
            if (type == "4")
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
            Channel channel;
            channel.id = JsonString(item, "id", "");
            channel.isDm = (guild.id == "@me");
            std::string type = JsonString(item, "type", "");
            if (type == "2" || type == "4" || type == "13" || channel.id.empty())
                continue;

            if (channel.isDm)
            {
                channel.name = BuildDmChannelName(item);
            }
            else
            {
                channel.name = JsonString(item, "name", "channel");
                std::string parentId = JsonString(item, "parent_id", "");
                size_t c = 0;
                for (c = 0; c < categories.size(); ++c)
                {
                    if (categories[c].first == parentId)
                    {
                        channel.categoryName = categories[c].second;
                        break;
                    }
                }
            }

            Channels.push_back(channel);
            std::string label;
            if (channel.isDm)
                label = "[DM] " + channel.name;
            else if (!channel.categoryName.empty())
                label = "[" + channel.categoryName + "] #" + channel.name;
            else
                label = "#" + channel.name;
            AddComboItem(ChannelList, label);
        }
        if (!Channels.empty())
        {
            SendMessage(ChannelList, CB_SETCURSEL, 0, 0);
            SelectedChannel = 0;
            LoadMessages("", "", true);
        }
        else SetStatus("No text channels.");
    }
    catch (const std::string& error) { SetStatus(error); }
}

static void LoadGuilds()
{
    try
    {
        SetStatus("Loading servers...");
        UpdatingLists = true;
        Guilds.clear();
        SendMessage(GuildList, CB_RESETCONTENT, 0, 0);
        Guild direct;
        direct.id = "@me";
        direct.name = "Direct Messages";
        Guilds.push_back(direct);
        AddComboItem(GuildList, direct.name);

        JsonValue list = DiscordApi(CurrentProxy, CurrentToken)
            .Get("/users/@me/guilds");
        int i = 0;
        for (i = 0; i < list.Count(); ++i)
        {
            const JsonValue& item = list.At(i);
            Guild guild;
            guild.id = JsonString(item, "id", "");
            guild.name = JsonString(item, "name", "Server");
            if (guild.id.empty()) continue;
            Guilds.push_back(guild);
            AddComboItem(GuildList, guild.name);
        }
        SendMessage(GuildList, CB_SETCURSEL, 0, 0);
        UpdatingLists = false;
        LoadChannels(0);
    }
    catch (const std::string& error)
    {
        UpdatingLists = false;
        SetStatus(error);
    }
}

static void LoadMessages(const std::string& paginationType,
                         const std::string& anchorId, bool selectNewest)
{
    try
    {
        if (SelectedChannel < 0 || (size_t)SelectedChannel >= Channels.size())
            return;
        SetStatus("Loading messages...");
        Messages.clear();
        SendMessage(MessageList, LB_RESETCONTENT, 0, 0);
        const Channel& channel = Channels[SelectedChannel];

        int countLimit = MessageLoadCount;
        if (countLimit < 1) countLimit = 1;
        if (countLimit > 100) countLimit = 100;

        char limitBuf[32];
        sprintf(limitBuf, "/channels/%s/messages?limit=%d",
                channel.id.c_str(), countLimit);
        std::string path(limitBuf);
        if (!paginationType.empty() && !anchorId.empty())
            path += "&" + paginationType + "=" + anchorId;

        JsonValue list = DiscordApi(CurrentProxy, CurrentToken).Get(path);
        int i = 0;
        for (i = list.Count() - 1; i >= 0; --i)
        {
            const JsonValue& item = list.At(i);
            Message message;
            message.id = JsonString(item, "id", "");
            message.content = JsonString(item, "content", "");
            const JsonValue& author = item.Get("author");
            message.author = JsonString(author, "global_name", "");
            if (message.author.empty())
                message.author = JsonString(author, "username", "User");

            const JsonValue& ref = item.Get("message_reference");
            message.replyToId = JsonString(ref, "message_id", "");

            if (message.id.empty()) continue;

            std::string timeStr = FormatSnowflakeTime(message.id);
            std::string line;
            if (!timeStr.empty()) line += "[" + timeStr + "] ";
            if (!message.replyToId.empty()) line += "[R] ";
            line += message.author + ": " + message.content;
            size_t j = 0;
            for (j = 0; j < line.size(); ++j)
                if (line[j] == '\r' || line[j] == '\n') line[j] = ' ';
            Messages.push_back(message);
            AddListItem(MessageList, line);
        }
        int count = (int)SendMessage(MessageList, LB_GETCOUNT, 0, 0);
        if (count > 0)
            SendMessage(MessageList, LB_SETCURSEL, selectNewest ? count - 1 : 0, 0);
        SetStatus("Ready");
    }
    catch (const std::string& error) { SetStatus(error); }
}

static void SendTypingIndicator()
{
    if (SelectedChannel < 0 || (size_t)SelectedChannel >= Channels.size())
        return;
    DWORD now = GetTickCount();
    if (LastTypingTick != 0 && (now - LastTypingTick) < 10000)
        return;
    LastTypingTick = now;
    try
    {
        const Channel& channel = Channels[SelectedChannel];
        DiscordApi(CurrentProxy, CurrentToken).Post(
            std::string("/channels/") + channel.id + "/typing", "{}");
    }
    catch (const std::string&) {}
}

static void ToggleReplyPing()
{
    SendReplyPing = !SendReplyPing;
    SetWindowText(PingButton, SendReplyPing ? TEXT("P:On") : TEXT("P:Off"));
    SetStatus(SendReplyPing ? "Reply ping ON." : "Reply ping OFF.");
}

static void ShowPreferences()
{
    int res = ShowSystemDialog(
        TEXT("Toggle 12-hour time format?\r\n(Yes = 12h AM/PM, No = 24h)"),
        TEXT("Preferences - Time Format"),
        MB_YESNO | MB_ICONQUESTION);
    Use12hTime = (res == IDYES);

    res = ShowSystemDialog(
        TEXT("Send typing indicator when sending messages?"),
        TEXT("Preferences - Typing"),
        MB_YESNO | MB_ICONQUESTION);
    AutoSendTyping = (res == IDYES);

    if (MessageLoadCount == 20)
        MessageLoadCount = 40;
    else if (MessageLoadCount == 40)
        MessageLoadCount = 10;
    else
        MessageLoadCount = 20;

    char buf[128];
    sprintf(buf, "Prefs: %s | Load=%d | Typ=%s",
            Use12hTime ? "12h" : "24h",
            MessageLoadCount,
            AutoSendTyping ? "On" : "Off");
    SetStatus(buf);
    if (InChatView && SelectedChannel >= 0)
        LoadMessages("", "", true);
}

static void ShowAbout()
{
    ShowSystemDialog(
        TEXT("Discofi Native\r\nWM2003SE / Smartphone\r\nBased on gtrxac Discord client"),
        TEXT("About Discofi"),
        MB_OK | MB_ICONINFORMATION);
    SetStatus("About shown.");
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
            SetStatus("token.txt not found next to exe.");
            ShowSystemDialog(
                TEXT("Place your token in token.txt next to Discofi.exe."),
                TEXT("Import Token"), MB_OK | MB_ICONINFORMATION);
            return;
        }

        DWORD size = GetFileSize(file, 0);
        if (size == INVALID_FILE_SIZE || size > 4096)
        {
            CloseHandle(file);
            throw std::string("Invalid token.txt file size.");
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
        SetStatus("Imported token from token.txt.");
        ShowSystemDialog(TEXT("Token loaded from token.txt."),
                         TEXT("Import Token"), MB_OK | MB_ICONINFORMATION);
    }
    catch (const std::string& error)
    {
        SetStatus(error);
        TString errWide(Utf8ToWide(error));
        ShowSystemDialog(errWide.c_str(), TEXT("Discofi"),
                         MB_OK | MB_ICONERROR);
    }
}

static std::string FormatApiLoginError(const std::string& rawError)
{
    if (rawError.empty())
        return "Unable to reach TLSP proxy or Discord API.";
    if (rawError.find("captcha") != std::string::npos ||
        rawError.find("CAPTCHA") != std::string::npos)
        return "A CAPTCHA was received from Discord.";
    return rawError;
}

static void ShowLoginError(const std::string& reason)
{
    std::string formatted = FormatApiLoginError(reason);
    SetStatus("Login fail: " + formatted);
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

static void Login()
{
    try
    {
        CurrentProxy = TrimProxyUrl(WideToUtf8(ReadControl(ProxyEdit)));
        CurrentToken = TrimAndCapToken(WideToUtf8(ReadControl(TokenEdit)));
        if (CurrentProxy.empty())
            CurrentProxy = DefaultTlspProxy;

        if (CurrentToken.empty())
        {
            ShowLoginError("Enter a Discord token or import token.txt.");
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

        SetStatus("Connecting via TLSP proxy...");
        JsonValue me = DiscordApi(CurrentProxy, CurrentToken).Get("/users/@me");
        LoggedInUsername = FetchLoggedInUserLabel(me);

        Storage::SaveProxy(CurrentProxy);
        Storage::SaveToken(CurrentToken);
        ShowChat();
        LoadGuilds();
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
        ShowLoginError("Unexpected error during login.");
    }
}

static void SendChatMessage(bool asReply)
{
    try
    {
        if (SelectedChannel < 0) throw std::string("Select a text channel.");
        std::string content = ReadControlUtf8(MessageEdit);
        if (content.find_first_not_of(" \t\r\n") == std::string::npos) return;

        std::string body = "{\"content\":" + JsonValue::StringifyString(content);
        if (asReply)
        {
            int selected = (int)SendMessage(MessageList, LB_GETCURSEL, 0, 0);
            if (selected == LB_ERR || (size_t)selected >= Messages.size())
                throw std::string("Select a message to reply to.");
            body += ",\"message_reference\":{\"message_id\":\"" +
                    Messages[selected].id + "\"}";
            if (!SendReplyPing)
                body += ",\"allowed_mentions\":{\"replied_user\":false}";
        }
        body += "}";

        if (AutoSendTyping)
            SendTypingIndicator();
        const Channel& channel = Channels[SelectedChannel];
        DiscordApi(CurrentProxy, CurrentToken).Post(
            std::string("/channels/") + channel.id + "/messages", body);
        SetWindowText(MessageEdit, TEXT(""));
        LoadMessages("", "", true);
    }
    catch (const std::string& error) { SetStatus(error); }
}

static void EditMessage()
{
    try
    {
        int selected = (int)SendMessage(MessageList, LB_GETCURSEL, 0, 0);
        if (selected == LB_ERR || SelectedChannel < 0 ||
            (size_t)selected >= Messages.size())
            throw std::string("Select a message to edit.");
        std::string content = ReadControlUtf8(MessageEdit);
        if (content.empty()) throw std::string("Enter the replacement text first.");
        std::string body = "{\"content\":" + JsonValue::StringifyString(content) + "}";
        const Channel& channel = Channels[SelectedChannel];
        DiscordApi(CurrentProxy, CurrentToken).Patch(
            std::string("/channels/") + channel.id + "/messages/" +
            Messages[selected].id, body);
        SetWindowText(MessageEdit, TEXT(""));
        LoadMessages("", "", true);
    }
    catch (const std::string& error) { SetStatus(error); }
}

static void DeleteMessage()
{
    try
    {
        int selected = (int)SendMessage(MessageList, LB_GETCURSEL, 0, 0);
        if (selected == LB_ERR || SelectedChannel < 0 ||
            (size_t)selected >= Messages.size())
            throw std::string("Select a message to delete.");
        if (ShowSystemDialog(TEXT("Delete the selected message?"),
                             TEXT("Discofi"), MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
        const Channel& channel = Channels[SelectedChannel];
        DiscordApi(CurrentProxy, CurrentToken).Delete(
            std::string("/channels/") + channel.id + "/messages/" +
            Messages[selected].id);
        LoadMessages("", "", true);
    }
    catch (const std::string& error) { SetStatus(error); }
}

static void Logout()
{
    if (ShowSystemDialog(TEXT("Remove the saved token?"), TEXT("Discofi"),
                         MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    try
    {
        Storage::SaveToken("");
        CurrentToken = "";
        LoggedInUsername = "";
        SetWindowText(TokenEdit, TEXT(""));
        ShowLogin();
    }
    catch (const std::string& error) { SetStatus(error); }
}

static void PromptQuit()
{
    if (QuittingPrompt) return;
    QuittingPrompt = true;
    int answer = ShowSystemDialog(TEXT("Quit Discofi Native?"), TEXT("Discofi"),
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
    RECT client;
    GetClientRect(window, &client);
    int width = client.right - client.left;
    int height = client.bottom - client.top;
    int margin = 2;
    int row = 20;
    int editHeight = 19;
    int buttonHeight = 19;
    int bottomReserve = 2;

    int btnW = (width - margin * 2 - 4) / 2;
    MoveWindow(ProxyLabel, margin, 4, width - margin * 2, 16, TRUE);
    MoveWindow(ProxyEdit, margin, 21, width - margin * 2, editHeight, TRUE);
    MoveWindow(TokenLabel, margin, 44, width - margin * 2, 16, TRUE);
    MoveWindow(TokenEdit, margin, 61, width - margin * 2, editHeight, TRUE);
    MoveWindow(ImportTokenButton, margin, 85, btnW, 22, TRUE);
    MoveWindow(LoginButton, margin + btnW + 4, 85,
               width - margin - (margin + btnW + 4), 22, TRUE);
    MoveWindow(StatusText, margin, 111, width - margin * 2, 34, TRUE);

    MoveWindow(GuildList, margin, 2, width - margin * 2, row, TRUE);
    MoveWindow(ChannelList, margin, 23, width - margin * 2, row, TRUE);
    MoveWindow(StatusText, margin, 44, width - margin * 2, 14, TRUE);

    int rowsBottomReserve = editHeight + buttonHeight * 2 + bottomReserve + 4;
    int messagesTop = 59;
    int messageTop = height - rowsBottomReserve;
    if (messageTop < messagesTop + 32) messageTop = messagesTop + 32;

    MoveWindow(MessageList, margin, messagesTop, width - margin * 2,
               messageTop - messagesTop - 2, TRUE);
    MoveWindow(MessageEdit, margin, messageTop, width - margin * 2,
               editHeight, TRUE);

    int row1Top = messageTop + editHeight + 2;
    int w1 = (width - margin * 2) / 5;
    MoveWindow(OlderButton, margin, row1Top, w1, buttonHeight, TRUE);
    MoveWindow(NewerButton, margin + w1, row1Top, w1, buttonHeight, TRUE);
    MoveWindow(RefreshButton, margin + w1 * 2, row1Top, w1, buttonHeight, TRUE);
    MoveWindow(TypingButton, margin + w1 * 3, row1Top, w1, buttonHeight, TRUE);
    MoveWindow(SendButton, margin + w1 * 4, row1Top,
               width - margin - (margin + w1 * 4), buttonHeight, TRUE);

    int row2Top = row1Top + buttonHeight + 2;
    int w2 = (width - margin * 2) / 5;
    MoveWindow(ReplyButton, margin, row2Top, w2, buttonHeight, TRUE);
    MoveWindow(PingButton, margin + w2, row2Top, w2, buttonHeight, TRUE);
    MoveWindow(EditButton, margin + w2 * 2, row2Top, w2, buttonHeight, TRUE);
    MoveWindow(DeleteButton, margin + w2 * 3, row2Top, w2, buttonHeight, TRUE);
    MoveWindow(LogoutButton, margin + w2 * 4, row2Top,
               width - margin - (margin + w2 * 4), buttonHeight, TRUE);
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
    ProxyLabel = AddControl(TEXT("STATIC"), TEXT("TLSP proxy (127.0.0.1:80)"),
                            SS_LEFT, ID_PROXY_LABEL, window);
    ProxyEdit = AddControl(TEXT("EDIT"), TEXT(""), WS_BORDER | ES_AUTOHSCROLL |
                           WS_TABSTOP, ID_PROXY, window);
    TokenLabel = AddControl(TEXT("STATIC"), TEXT("Discord token"), SS_LEFT,
                            ID_TOKEN_LABEL, window);
    TokenEdit = AddControl(TEXT("EDIT"), TEXT(""), WS_BORDER | ES_AUTOHSCROLL |
                           ES_PASSWORD | WS_TABSTOP, ID_TOKEN, window);
    ImportTokenButton = AddControl(TEXT("BUTTON"), TEXT("File"),
                                   BS_PUSHBUTTON | WS_TABSTOP,
                                   ID_IMPORT_TOKEN, window);
    LoginButton = AddControl(TEXT("BUTTON"), TEXT("Login"),
                           BS_PUSHBUTTON | WS_TABSTOP, ID_LOGIN, window);
    StatusText = AddControl(TEXT("STATIC"), TEXT(""), SS_LEFT, ID_STATUS, window);
    GuildList = AddControl(TEXT("COMBOBOX"), TEXT(""), CBS_DROPDOWNLIST |
                          WS_VSCROLL | WS_TABSTOP, ID_GUILDS, window);
    ChannelList = AddControl(TEXT("COMBOBOX"), TEXT(""), CBS_DROPDOWNLIST |
                            WS_VSCROLL | WS_TABSTOP, ID_CHANNELS, window);
    MessageList = AddControl(TEXT("LISTBOX"), TEXT(""), LBS_NOTIFY |
                            LBS_NOINTEGRALHEIGHT | WS_BORDER | WS_VSCROLL |
                            WS_TABSTOP, ID_MESSAGES, window);
    MessageEdit = AddControl(TEXT("EDIT"), TEXT(""), WS_BORDER |
                            ES_AUTOHSCROLL | WS_TABSTOP, ID_MESSAGE, window);
    OlderButton = AddControl(TEXT("BUTTON"), TEXT("Old"), BS_PUSHBUTTON |
                            WS_TABSTOP, ID_OLDER, window);
    NewerButton = AddControl(TEXT("BUTTON"), TEXT("New"), BS_PUSHBUTTON |
                            WS_TABSTOP, ID_NEWER, window);
    RefreshButton = AddControl(TEXT("BUTTON"), TEXT("Ref"), BS_PUSHBUTTON |
                              WS_TABSTOP, ID_REFRESH, window);
    TypingButton = AddControl(TEXT("BUTTON"), TEXT("Typ"), BS_PUSHBUTTON |
                              WS_TABSTOP, ID_TYPING, window);
    SendButton = AddControl(TEXT("BUTTON"), TEXT("Send"), BS_PUSHBUTTON |
                           WS_TABSTOP, ID_SEND, window);
    ReplyButton = AddControl(TEXT("BUTTON"), TEXT("Rpl"), BS_PUSHBUTTON |
                            WS_TABSTOP, ID_REPLY, window);
    PingButton = AddControl(TEXT("BUTTON"), TEXT("P:On"), BS_PUSHBUTTON |
                           WS_TABSTOP, ID_PING, window);
    EditButton = AddControl(TEXT("BUTTON"), TEXT("Edit"), BS_PUSHBUTTON |
                           WS_TABSTOP, ID_EDIT, window);
    DeleteButton = AddControl(TEXT("BUTTON"), TEXT("Del"), BS_PUSHBUTTON |
                             WS_TABSTOP, ID_DELETE, window);
    LogoutButton = AddControl(TEXT("BUTTON"), TEXT("Out"), BS_PUSHBUTTON |
                             WS_TABSTOP, ID_LOGOUT, window);

    AttachButtonSubclass(ImportTokenButton);
    AttachButtonSubclass(LoginButton);
    AttachButtonSubclass(OlderButton);
    AttachButtonSubclass(NewerButton);
    AttachButtonSubclass(RefreshButton);
    AttachButtonSubclass(TypingButton);
    AttachButtonSubclass(SendButton);
    AttachButtonSubclass(ReplyButton);
    AttachButtonSubclass(PingButton);
    AttachButtonSubclass(EditButton);
    AttachButtonSubclass(DeleteButton);
    AttachButtonSubclass(LogoutButton);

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
        RecreateSystemBrushes();
        HideCloseButton(window);
        EnsureTaskbarVisible(window);
        SetupSmartphoneSoftkeys(window);
        try { CreateControls(window); }
        catch (const std::string& error)
        {
            CleanupSmartphoneSoftkeys(window);
            if (WindowBrush != 0) { DeleteObject(WindowBrush); WindowBrush = 0; }
            if (FaceBrush != 0) { DeleteObject(FaceBrush); FaceBrush = 0; }
            TString errWide(Utf8ToWide(error));
            ShowSystemDialog(errWide.c_str(), TEXT("Discofi"),
                             MB_OK | MB_ICONERROR);
            return -1;
        }
        return 0;

    case WM_SYSCOLORCHANGE:
        RecreateSystemBrushes();
        ForceFullScreenRedraw();
        return 0;

    case WM_CTLCOLORSTATIC:
        {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));
            SetBkColor(hdc, GetSysColor(COLOR_BTNFACE));
            return (LRESULT)FaceBrush;
        }

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, GetSysColor(COLOR_WINDOWTEXT));
            SetBkColor(hdc, GetSysColor(COLOR_WINDOW));
            return (LRESULT)WindowBrush;
        }

    case WM_CTLCOLORBTN:
        {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, GetSysColor(COLOR_BTNTEXT));
            SetBkColor(hdc, GetSysColor(COLOR_BTNFACE));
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
        if (ProxyEdit != 0) Layout(window);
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
        if (RunCommandId((int)LOWORD(wParam)))
            return 0;
        if (HIWORD(wParam) == CBN_SELCHANGE && !UpdatingLists)
        {
            if (LOWORD(wParam) == ID_GUILDS)
                LoadChannels((int)SendMessage(GuildList, CB_GETCURSEL, 0, 0));
            else if (LOWORD(wParam) == ID_CHANNELS)
            {
                SelectedChannel = (int)SendMessage(ChannelList, CB_GETCURSEL, 0, 0);
                LoadMessages("", "", true);
            }
            return 0;
        }
        return 0;

    case WM_DESTROY:
        CloseActiveMenu();
        CleanupSmartphoneSoftkeys(window);
        if (WindowBrush != 0) { DeleteObject(WindowBrush); WindowBrush = 0; }
        if (FaceBrush != 0) { DeleteObject(FaceBrush); FaceBrush = 0; }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(window, message, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPTSTR, int showCommand)
{
    AppInstance = instance;
    WNDCLASS windowClass;
    ZeroMemory(&windowClass, sizeof(windowClass));
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = WindowProcedure;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursor(0, IDC_ARROW);
    windowClass.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    windowClass.lpszClassName = WindowClassName;
    if (!RegisterClass(&windowClass))
        return 1;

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
    if (window == 0) return 1;
    ShowWindow(window, showCommand);
    UpdateWindow(window);

    MSG message;
    while (GetMessage(&message, 0, 0, 0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessage(&message);
    }
    return (int)message.wParam;
}
