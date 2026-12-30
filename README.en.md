<p align="center">
  <img src="assets/DumbIME.png" width="88" alt="DumbIME logo">
</p>
<h1 align="center">DumbIME</h1>
<p align="center"><a href="README.md">简体中文</a> / <strong>English</strong></p>
<p align="center">Switch keyboard layouts automatically on Windows. Keep English locked in games and switch to Chinese when you open Notepad.</p>

<p align="center">
  <img src="assets/screenshot.png" width="570" alt="DumbIME with English locked for Steam games and Fallout 76, and Simplified Chinese selected for Notepad">
</p>

## Quick start

Use the top-right menu to choose English, Simplified Chinese, Traditional Chinese, or Japanese. By default, DumbIME follows the Windows display language and falls back to English.

1. Click **Add app**, select an `.exe`, and choose a keyboard layout.
2. **Lock** the layout to keep it active, or **unlock** it to switch only when the app gains focus. When you leave the app, DumbIME tries to restore your previous layout.
3. Turn on **Steam** to apply one rule to your library. Expand the list and click the block icon next to a game to exclude it from automatic switching. Click again to undo.

Closing the window keeps DumbIME running in the system tray. Right-click the tray icon to pause or quit.

DumbIME checks GitHub for stable releases on launch or when you return to the window, at most once an hour per session. Choose **Download update**, quit from the tray, then replace DumbIME.exe. **Remind me later** pauses reminders for 24 hours.

## Development

Windows 11 x64 / C++20 / WinUI 3

Run these commands from the repository root in Visual Studio's x64 Developer PowerShell.

```powershell
pwsh -File .\prepare.ps1
.\release.cmd
```

The single-file build (`release\DumbIME.exe`) uses Windows App Runtime 1.8 x64. See the [developer guide (Chinese)](DEV.md) for other build options and tests.
