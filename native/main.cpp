#include <windows.h>
#include <tchar.h>
#include <string>
#include <vector>

#if defined(_WIN32_WCE)
#include <typeinfo>

type_info::~type_info() {}
#endif

#include "DiscordApi.hpp"
#include "Storage.hpp"

struct Guild
{
    std::string id;
    std::string name;
};

struct Channel
{
    std::string id;
    std::string name;
};

struct Message
{
    std::string id;
    std::string content;
};

enum ControlId
{
    ID_PROXY_LABEL = 100,
    ID_PROXY,
    ID_TOKEN_LABEL,
    ID_TOKEN,
    ID_LOGIN,
    ID_STATUS,
    ID_GUILDS,
    ID_CHANNELS,
    ID_MESSAGES,
    ID_MESSAGE,
    ID_REFRESH,
    ID_SEND,
    ID_EDIT,
    ID_DELETE,
    ID_LOGOUT
};

static const TCHAR* WindowClassName = TEXT("DiscofiNativeWindow");
static HINSTANCE AppInstance;
static HWND MainWindow;
static HWND ProxyLabel;
static HWND ProxyEdit;
static HWND TokenLabel;
static HWND TokenEdit;
static HWND LoginButton;
static HWND StatusText;
static HWND GuildList;
static HWND ChannelList;
static HWND MessageList;
static HWND MessageEdit;
static HWND RefreshButton;
static HWND SendButton;
static HWND EditButton;
static HWND DeleteButton;
static HWND LogoutButton;
static bool UpdatingLists = false;
static bool InChatView = false;
static std::string CurrentToken;
static std::string CurrentProxy;
static std::vector<Guild> Guilds;
static std::vector<Channel> Channels;
static std::vector<Message> Messages;
static int SelectedChannel = -1;

static void Layout(HWND window);
static void LoadMessages();
static void Login();
static void SendChatMessage();
static void EditMessage();
static void DeleteMessage();
static void Logout();

static std::wstring Utf8ToWide(const std::string& input)
{
    if (input.empty()) return std::wstring();
    int count = MultiByteToWideChar(CP_UTF8, 0, input.c_str(),
                                    (int)input.size(), 0, 0);
    if (count <= 0) throw std::string("Could not decode UTF-8 text.");
    std::wstring output(count, L'\0');
    if (MultiByteToWideChar(CP_UTF8, 0, input.c_str(), (int)input.size(),
                            &output[0], count) != count)
        throw std::string("Could not decode UTF-8 text.");
    return output;
}

static std::string WideToUtf8(const std::wstring& input)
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

static std::wstring ReadControl(HWND control)
{
    int length = GetWindowTextLength(control);
    std::wstring value(length + 1, L'\0');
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
        std::wstring wide = Utf8ToWide(value);
        SetWindowText(StatusText, wide.c_str());
    }
}

static void FocusFirstVisibleControl()
{
    if (!InChatView)
    {
        if (ProxyEdit && IsWindowVisible(ProxyEdit)) SetFocus(ProxyEdit);
    }
    else
    {
        if (GuildList && IsWindowVisible(GuildList)) SetFocus(GuildList);
    }
}

static void CycleFocus(BOOL previous)
{
    HWND current = GetFocus();
    if (!current || !IsChild(MainWindow, current))
    {
        FocusFirstVisibleControl();
        return;
    }

    HWND next = GetNextDlgTabItem(MainWindow, current, previous);
    int safety = 0;
    while (next && next != current && safety < 32)
    {
        if (IsWindowVisible(next) && IsWindowEnabled(next))
        {
            SetFocus(next);
            return;
        }
        next = GetNextDlgTabItem(MainWindow, next, previous);
        ++safety;
    }
}

static bool IsEditControl(HWND hwnd)
{
    return hwnd == ProxyEdit || hwnd == TokenEdit || hwnd == MessageEdit;
}

static bool IsButtonControl(HWND hwnd)
{
    return hwnd == LoginButton || hwnd == RefreshButton || hwnd == SendButton ||
           hwnd == EditButton || hwnd == DeleteButton || hwnd == LogoutButton;
}

static bool HandleSmartphoneKeyDown(WPARAM key)
{
    HWND focused = GetFocus();

    if (key == VK_TAB)
    {
        CycleFocus((GetKeyState(VK_SHIFT) & 0x8000) != 0);
        return true;
    }

    if (key == VK_RETURN)
    {
        if (IsButtonControl(focused))
        {
            SendMessage(focused, BM_CLICK, 0, 0);
            return true;
        }
        if (focused == ProxyEdit || focused == TokenEdit)
        {
            Login();
            return true;
        }
        if (focused == MessageEdit)
        {
            SendChatMessage();
            return true;
        }
        if (focused == MessageList)
        {
            if (MessageEdit && IsWindowVisible(MessageEdit))
                SetFocus(MessageEdit);
            return true;
        }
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

    if (focused == MessageList && (key == VK_UP || key == VK_DOWN))
    {
        int count = (int)SendMessage(MessageList, LB_GETCOUNT, 0, 0);
        if (count > 0)
        {
            int cur = (int)SendMessage(MessageList, LB_GETCURSEL, 0, 0);
            if (cur == LB_ERR) cur = (key == VK_DOWN) ? 0 : count - 1;
            else cur += (key == VK_DOWN) ? 1 : -1;
            if (cur < 0) cur = 0;
            if (cur >= count) cur = count - 1;
            SendMessage(MessageList, LB_SETCURSEL, cur, 0);
            return true;
        }
    }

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
    ShowWindow(LoginButton, SW_SHOW);
    ShowWindow(StatusText, SW_SHOW);

    ShowWindow(GuildList, SW_HIDE);
    ShowWindow(ChannelList, SW_HIDE);
    ShowWindow(MessageList, SW_HIDE);
    ShowWindow(MessageEdit, SW_HIDE);
    ShowWindow(RefreshButton, SW_HIDE);
    ShowWindow(SendButton, SW_HIDE);
    ShowWindow(EditButton, SW_HIDE);
    ShowWindow(DeleteButton, SW_HIDE);
    ShowWindow(LogoutButton, SW_HIDE);
    SetStatus("D-Pad/Tab to move, Enter to select.");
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
    ShowWindow(LoginButton, SW_HIDE);

    ShowWindow(GuildList, SW_SHOW);
    ShowWindow(ChannelList, SW_SHOW);
    ShowWindow(MessageList, SW_SHOW);
    ShowWindow(MessageEdit, SW_SHOW);
    ShowWindow(RefreshButton, SW_SHOW);
    ShowWindow(SendButton, SW_SHOW);
    ShowWindow(EditButton, SW_SHOW);
    ShowWindow(DeleteButton, SW_SHOW);
    ShowWindow(LogoutButton, SW_SHOW);
    SetStatus("Loading servers...");
    if (GuildList) SetFocus(GuildList);
}

static void AddComboItem(HWND combo, const std::string& value)
{
    std::wstring wide = Utf8ToWide(value);
    SendMessage(combo, CB_ADDSTRING, 0, (LPARAM)wide.c_str());
}

static void AddListItem(HWND list, const std::string& value)
{
    std::wstring wide = Utf8ToWide(value);
    SendMessage(list, LB_ADDSTRING, 0, (LPARAM)wide.c_str());
}

static std::string JsonString(const JsonValue& object, const char* field,
                              const std::string& fallback)
{
    const JsonValue& value = object.Get(field);
    return value.GetType() == JsonValue::String ||
           value.GetType() == JsonValue::Number ? value.AsString() : fallback;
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
        for (int i = 0; i < list.Count(); ++i)
        {
            const JsonValue& item = list.At(i);
            Channel channel;
            channel.id = JsonString(item, "id", "");
            channel.name = JsonString(item, "name", "");
            std::string type = JsonString(item, "type", "");
            if (channel.name.empty())
            {
                const JsonValue& recipients = item.Get("recipients");
                if (recipients.Count() > 0)
                {
                    channel.name = JsonString(recipients.At(0), "global_name", "");
                    if (channel.name.empty())
                        channel.name = JsonString(recipients.At(0), "username", "");
                }
            }
            if (channel.name.empty()) channel.name = "Channel";
            if (type == "2" || type == "4" || channel.id.empty()) continue;
            Channels.push_back(channel);
            AddComboItem(ChannelList, channel.name);
        }
        if (!Channels.empty())
        {
            SendMessage(ChannelList, CB_SETCURSEL, 0, 0);
            SelectedChannel = 0;
            LoadMessages();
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
        for (int i = 0; i < list.Count(); ++i)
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

static void LoadMessages()
{
    try
    {
        if (SelectedChannel < 0 || (size_t)SelectedChannel >= Channels.size())
            return;
        SetStatus("Loading messages...");
        Messages.clear();
        SendMessage(MessageList, LB_RESETCONTENT, 0, 0);
        const Channel& channel = Channels[SelectedChannel];
        JsonValue list = DiscordApi(CurrentProxy, CurrentToken).Get(
            std::string("/channels/") + channel.id + "/messages?limit=25");
        for (int i = list.Count() - 1; i >= 0; --i)
        {
            const JsonValue& item = list.At(i);
            Message message;
            message.id = JsonString(item, "id", "");
            message.content = JsonString(item, "content", "");
            const JsonValue& author = item.Get("author");
            std::string authorName = JsonString(author, "global_name", "");
            if (authorName.empty()) authorName = JsonString(author, "username", "User");
            if (message.id.empty()) continue;

            std::string line = authorName + ": " + message.content;
            for (size_t j = 0; j < line.size(); ++j)
                if (line[j] == '\r' || line[j] == '\n') line[j] = ' ';
            Messages.push_back(message);
            AddListItem(MessageList, line);
        }
        int count = (int)SendMessage(MessageList, LB_GETCOUNT, 0, 0);
        if (count > 0)
            SendMessage(MessageList, LB_SETCURSEL, count - 1, 0);
        SetStatus("Ready");
    }
    catch (const std::string& error) { SetStatus(error); }
}

static void Login()
{
    try
    {
        CurrentProxy = WideToUtf8(ReadControl(ProxyEdit));
        CurrentToken = WideToUtf8(ReadControl(TokenEdit));
        while (!CurrentProxy.empty() && CurrentProxy[CurrentProxy.size() - 1] == ' ')
            CurrentProxy.erase(CurrentProxy.size() - 1);
        while (!CurrentToken.empty() && CurrentToken[CurrentToken.size() - 1] == ' ')
            CurrentToken.erase(CurrentToken.size() - 1);
        if (CurrentToken.empty()) throw std::string("Enter a Discord token.");
        if (CurrentProxy.empty()) CurrentProxy = "http://127.0.0.1:80";
        SetStatus("Checking token...");
        DiscordApi(CurrentProxy, CurrentToken).Get("/users/@me");
        Storage::SaveProxy(CurrentProxy);
        Storage::SaveToken(CurrentToken);
        ShowChat();
        LoadGuilds();
    }
    catch (const std::string& error) { SetStatus(error); }
}

static void SendChatMessage()
{
    try
    {
        if (SelectedChannel < 0) throw std::string("Select a text channel.");
        std::string content = ReadControlUtf8(MessageEdit);
        if (content.find_first_not_of(" \t\r\n") == std::string::npos) return;
        std::string body = "{\"content\":" + JsonValue::StringifyString(content) + "}";
        const Channel& channel = Channels[SelectedChannel];
        DiscordApi(CurrentProxy, CurrentToken).Post(
            std::string("/channels/") + channel.id + "/messages", body);
        SetWindowText(MessageEdit, TEXT(""));
        LoadMessages();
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
        LoadMessages();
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
        if (MessageBox(MainWindow, TEXT("Delete the selected message?"),
                       TEXT("Discofi"), MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
        const Channel& channel = Channels[SelectedChannel];
        DiscordApi(CurrentProxy, CurrentToken).Delete(
            std::string("/channels/") + channel.id + "/messages/" +
            Messages[selected].id);
        LoadMessages();
    }
    catch (const std::string& error) { SetStatus(error); }
}

static void Logout()
{
    if (MessageBox(MainWindow, TEXT("Remove the saved token?"), TEXT("Discofi"),
                   MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;
    try
    {
        Storage::SaveToken("");
        CurrentToken = "";
        SetWindowText(TokenEdit, TEXT(""));
        ShowLogin();
    }
    catch (const std::string& error) { SetStatus(error); }
}

static void Layout(HWND window)
{
    RECT client;
    GetClientRect(window, &client);
    int width = client.right - client.left;
    int height = client.bottom - client.top;
    int margin = 2;
    int row = 20;
    int editHeight = 20;
    int buttonHeight = 21;

    MoveWindow(ProxyLabel, margin, 4, width - margin * 2, 16, TRUE);
    MoveWindow(ProxyEdit, margin, 21, width - margin * 2, editHeight, TRUE);
    MoveWindow(TokenLabel, margin, 45, width - margin * 2, 16, TRUE);
    MoveWindow(TokenEdit, margin, 62, width - margin * 2, editHeight, TRUE);
    MoveWindow(LoginButton, margin, 87, width - margin * 2, buttonHeight, TRUE);
    MoveWindow(StatusText, margin, 112, width - margin * 2, 34, TRUE);

    MoveWindow(GuildList, margin, 2, width - margin * 2, row, TRUE);
    MoveWindow(ChannelList, margin, 24, width - margin * 2, row, TRUE);
    MoveWindow(StatusText, margin, 46, width - margin * 2, 15, TRUE);
    int messagesTop = 63;
    int messageTop = height - editHeight - buttonHeight - 5;
    if (messageTop < messagesTop + 36) messageTop = messagesTop + 36;
    MoveWindow(MessageList, margin, messagesTop, width - margin * 2,
               messageTop - messagesTop - 2, TRUE);
    MoveWindow(MessageEdit, margin, messageTop, width - margin * 2,
               editHeight, TRUE);
    int buttonTop = messageTop + editHeight + 2;
    int buttonWidth = (width - margin * 2) / 5;
    MoveWindow(RefreshButton, margin, buttonTop, buttonWidth, buttonHeight, TRUE);
    MoveWindow(SendButton, margin + buttonWidth, buttonTop, buttonWidth, buttonHeight, TRUE);
    MoveWindow(EditButton, margin + buttonWidth * 2, buttonTop, buttonWidth, buttonHeight, TRUE);
    MoveWindow(DeleteButton, margin + buttonWidth * 3, buttonTop, buttonWidth, buttonHeight, TRUE);
    MoveWindow(LogoutButton, margin + buttonWidth * 4, buttonTop,
               width - margin - (margin + buttonWidth * 4), buttonHeight, TRUE);
}

static void CreateControls(HWND window)
{
    ProxyLabel = AddControl(TEXT("STATIC"), TEXT("tlsp proxy URL"), SS_LEFT,
                            ID_PROXY_LABEL, window);
    ProxyEdit = AddControl(TEXT("EDIT"), TEXT(""), WS_BORDER | ES_AUTOHSCROLL |
                           WS_TABSTOP, ID_PROXY, window);
    TokenLabel = AddControl(TEXT("STATIC"), TEXT("Discord token"), SS_LEFT,
                            ID_TOKEN_LABEL, window);
    TokenEdit = AddControl(TEXT("EDIT"), TEXT(""), WS_BORDER | ES_AUTOHSCROLL |
                           ES_PASSWORD | WS_TABSTOP, ID_TOKEN, window);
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
    RefreshButton = AddControl(TEXT("BUTTON"), TEXT("Ref"), BS_PUSHBUTTON |
                              WS_TABSTOP, ID_REFRESH, window);
    SendButton = AddControl(TEXT("BUTTON"), TEXT("Send"), BS_PUSHBUTTON |
                           WS_TABSTOP, ID_SEND, window);
    EditButton = AddControl(TEXT("BUTTON"), TEXT("Edit"), BS_PUSHBUTTON |
                           WS_TABSTOP, ID_EDIT, window);
    DeleteButton = AddControl(TEXT("BUTTON"), TEXT("Del"), BS_PUSHBUTTON |
                             WS_TABSTOP, ID_DELETE, window);
    LogoutButton = AddControl(TEXT("BUTTON"), TEXT("Out"), BS_PUSHBUTTON |
                             WS_TABSTOP, ID_LOGOUT, window);

    std::wstring proxy = Utf8ToWide(Storage::LoadProxy());
    std::wstring token = Utf8ToWide(Storage::LoadToken());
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
        try { CreateControls(window); }
        catch (const std::string& error)
        {
            MessageBox(window, Utf8ToWide(error).c_str(), TEXT("Discofi"),
                       MB_OK | MB_ICONERROR);
            return -1;
        }
        return 0;

    case WM_SIZE:
        if (ProxyEdit != 0) Layout(window);
        return 0;

    case WM_KEYDOWN:
        if (HandleSmartphoneKeyDown(wParam))
            return 0;
        break;

    case WM_COMMAND:
        if (HIWORD(wParam) == CBN_SELCHANGE && !UpdatingLists)
        {
            if (LOWORD(wParam) == ID_GUILDS)
                LoadChannels((int)SendMessage(GuildList, CB_GETCURSEL, 0, 0));
            else if (LOWORD(wParam) == ID_CHANNELS)
            {
                SelectedChannel = (int)SendMessage(ChannelList, CB_GETCURSEL, 0, 0);
                LoadMessages();
            }
            return 0;
        }
        if (HIWORD(wParam) == BN_CLICKED)
        {
            switch (LOWORD(wParam))
            {
            case ID_LOGIN: Login(); break;
            case ID_REFRESH:
                if (SelectedChannel >= 0) LoadMessages();
                else LoadGuilds();
                break;
            case ID_SEND: SendChatMessage(); break;
            case ID_EDIT: EditMessage(); break;
            case ID_DELETE: DeleteMessage(); break;
            case ID_LOGOUT: Logout(); break;
            }
        }
        return 0;

    case WM_DESTROY:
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
    windowClass.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    windowClass.lpszClassName = WindowClassName;
    if (!RegisterClass(&windowClass))
        return 1;

    int width = GetSystemMetrics(SM_CXSCREEN);
    int height = GetSystemMetrics(SM_CYSCREEN);
    HWND window = CreateWindow(WindowClassName, TEXT("Discofi Native"),
                               WS_VISIBLE | WS_CAPTION | WS_SYSMENU,
                               0, 0, width, height, 0, 0, instance, 0);
    if (window == 0) return 1;
    ShowWindow(window, showCommand);
    UpdateWindow(window);

    MSG message;
    while (GetMessage(&message, 0, 0, 0) > 0)
    {
        if (message.message == WM_KEYDOWN && HandleSmartphoneKeyDown(message.wParam))
            continue;
        TranslateMessage(&message);
        DispatchMessage(&message);
    }
    return (int)message.wParam;
}
