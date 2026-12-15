# Discofi for Windows Mobile 2003SE Smartphone — Native

This is a native C++ Win32 port for Windows Mobile 2003SE Smartphone. It targets ARMV4 and does **not** use .NET Compact Framework, Java, or any managed runtime.

The client uses a configured local HTTP proxy such as `tlsp` to carry Discord API requests over TLS. The application itself does not implement TLS.

## Current features

- Verify and save a Discord user token (or load from `token.txt` beside the executable)
- List servers and direct-message conversations
- List text channels (with category labels and send-permission checks) and load messages with older/newer pagination
- Send, reply (with optional reply ping toggle), edit, and delete messages
- Render formatted message text, mentions, timestamps, embeds, and reaction badges
- Inspect message attachments (type, formatted size, URL, and quick URL insert into the message box) and insert `@mentions`
- Switch themes (System, Dark, Black), toggle 12h/24h time and Markdown formatting, and check/download GitHub release `.exe` updates
- Configure and save the local HTTP proxy address (`proxy.txt`) and preferences
- Native Win32 UI, smartphone softkey menu, and Winsock HTTP transport

This client uses HTTP requests via proxy rather than a live Gateway/WebSocket connection, so message updates require refresh or sending/editing/deleting. Password/MFA login, inline image decoding, voice, and threads are not implemented.

## Requirements

For a Windows XP development machine, use:

- Windows XP SP3 (32-bit is the simplest setup)
- Microsoft eMbedded Visual C++ 4.0 with the ARM compiler
- The Windows Mobile 2003 Smartphone SDK

Install the native C++ tools first, then install the Smartphone SDK so that its `Win32 (WCE ARMV4)` platform and libraries are available in eVC++.

### SDK download

- [Windows Mobile 2003 Smartphone SDK MSI](https://archive.org/download/WindowsMobileSDK/en_smartphone_2003_sdk.msi)

The MSI supplies the Smartphone platform headers, libraries, and device tools; it is **not** a compiler. eMbedded Visual C++ 4.0 supplies the native compiler/linker. Use Microsoft installation media or a trusted copy you are licensed to use. This repository does not redistribute either installer or any product key.

## Build with GitHub Actions

The `Build native Windows Mobile app` workflow installs the Smartphone SDK, verifies the eVC++ 4 installer signature, and builds the ARMV4 executable on a Windows runner. After a successful run, download `Discofi.exe` from the workflow run's **Artifacts** section. A tagged push publishes a release automatically; a manual run can optionally specify a release tag. The build stops if the archived eVC++ installer does not pass Microsoft Authenticode verification.

## Build on Windows XP

1. Install eMbedded Visual C++ 4.0 and verify that the ARMV4 compiler (`clarm.exe`) is installed.
2. Install the Smartphone 2003 SDK MSI linked above. Restart eVC++ if it was open during the SDK setup.
3. Download this repository's source ZIP from **Code > Download ZIP** on GitHub and extract it to a writable folder, for example `C:\src\Discofi-WM2003SE-Native`.
4. Open `DiscofiNative.vcw` in eMbedded Visual C++ 4.0. If the IDE asks to select a platform, choose **Win32 (WCE ARMV4)**.
5. Select the `DiscofiNative - Win32 (WCE ARMV4) Release` configuration.
6. Choose **Build > Rebuild All**. The project compiles native C++ source and links the Windows CE system and Winsock libraries; it has no CF references.
7. The ARM executable is written to:

```text
   ARMV4Rel\Discofi.exe
```

8. Copy `Discofi.exe` to the phone using ActiveSync or a storage card. Copy it to a writable folder: the application saves `token.txt`, `proxy.txt`, and settings beside the executable.

If the ARMV4 target is missing, rerun the Smartphone SDK setup and check that eVC++ is installed before the SDK. If the compiler reports missing `ws2.lib`, the SDK/platform libraries are not installed or the wrong platform configuration is selected.

## Configure and use

1. Start `tlsp` on the phone and configure it to forward HTTP requests to Discord's HTTPS API, including `Host: discord.com`.
2. Launch `Discofi.exe`.
3. Enter the local proxy URL. The default is `http://127.0.0.1:80`.
4. Enter a Discord user token (or tap **File** to load `token.txt`) and choose **Login**.
5. Select a server or **Direct Messages**, then select a conversation/channel. Select a message before replying, editing, deleting, or viewing attachments, or open **Menu** on the right softkey for additional actions.

The app sends API requests using `/api/v9`, sets `Host: discord.com`, and connects to the configured proxy using plain HTTP. It never makes direct HTTPS connections.

## Security

Discord user tokens grant account access. This client stores the token in `token.txt` beside the executable. Keep the device and this file secure; do not share, upload, or commit it. Proxy and preference settings are saved in the application folder.

## Project files

- `DiscofiNative.vcw` / `DiscofiNative.vcp`: eVC++ 4 ARMV4 application workspace and project
- `native/main.cpp`: native Windows UI, formatting, embeds/reactions, attachment details, and application logic
- `native/DiscordApi.cpp`: Winsock HTTP client, redirect handling, and Discord/GitHub REST wrapper
- `native/Json.cpp`: small JSON parser and string escaper
- `native/Storage.cpp`: proxy, token, and settings persistence
- `native/tests/json_tests.cpp`: host-side tests for JSON behavior

The `.NET CF` project remains in the separate [managed version](https://github.com/u19731/Discofi-WM2003SE). Host-side JSON tests can be run on a modern host with:

```sh
g++ -std=c++98 -Wall -Wextra -pedantic native/Json.cpp native/tests/json_tests.cpp -o json_tests
./json_tests
```
