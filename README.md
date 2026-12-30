<p align="center">
  <img src="assets/DumbIME.png" width="88" alt="DumbIME Logo">
</p>
<h1 align="center">DumbIME</h1>
<p align="center"><strong>简体中文</strong> / <a href="README.en.md">English</a></p>
<p align="center">按应用自动切换 Windows 输入法。游戏里固定英文，切回记事本用中文。</p>

<p align="center">
  <img src="assets/screenshot.png" width="570" alt="DumbIME 主界面，Steam 和 Fallout 76 固定英文，记事本切入时使用简体中文">
</p>

## 使用

右上角可切换简体中文、繁体中文、English 和日本語。默认跟随 Windows 显示语言，未支持的语言回退到英文。

1. 打开 DumbIME，点击 **添加应用**，选择 `.exe` 和输入法。
2. **锁定**会保持所选输入法，**解锁**只在切入应用时切换一次。离开时尝试恢复原来的输入法。
3. 开启 **Steam** 可批量设置游戏。展开列表，点击游戏右侧的禁止图标即可加入或移出黑名单。

关闭窗口后仍在托盘运行。右键托盘图标可暂停或退出。

启动或返回主窗口时自动检查 GitHub 正式版，最多每小时一次。选择 **下载更新** 后，从托盘退出并替换 DumbIME.exe。选择 **下次再说** 可暂停提醒 24 小时。

## 开发

Windows 11 x64 / C++20 / WinUI 3

在 Visual Studio 的 x64 开发者 PowerShell 中运行：

```powershell
pwsh -File .\prepare.ps1
.\release.cmd
```

生成的 `release\DumbIME.exe` 需要 Windows App Runtime 1.8 x64。其他构建方式和测试见 [开发指南](DEV.md)。
