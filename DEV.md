# DumbIME 开发指南

## 构建

本机验证环境为 Windows 11 x64、Visual Studio 2026（C++ 桌面开发）、Windows SDK 10.0.26100.0 和 PowerShell 7。

从项目根目录运行。建议先打开 **Developer PowerShell for VS** 并选择 x64 工具链，避免使用脚本中写死的本机 VS 路径。

| 命令 | 用途 |
| --- | --- |
| `pwsh -File .\prepare.ps1` | 首次构建时从 NuGet 下载依赖到 `deps\`，校验 SHA-256 并解包 |
| `.\release.cmd` | 生成单文件 `release\DumbIME.exe`，使用系统运行库 |
| `.\build.cmd` | 生成自带运行库的版本，分发整个 `bin\` 目录 |
| `.\release.cmd stage` | 只编译和测试，保留正在运行的发布版 |

覆盖 EXE 前从托盘退出。单文件版配置在 `%LOCALAPPDATA%\DumbIME\DumbIME.ini`，自带运行库版配置在 `bin\DumbIME.ini`。

## 代码

界面文案集中在 `Language.h`。配置文件的 `[UI]` 节使用 `Language=auto`、`zh-Hans`、`zh-Hant`、`en` 或 `ja`。界面语言与应用的键盘布局规则独立。

- `main.cpp` 管理 WinUI 窗口、规则列表和黑名单。`Icons.h` 读取并缓存本地图标。
- `Tray.h` 处理托盘、配置和前台窗口事件。`Guard.h` 通过 `WM_INPUTLANGCHANGEREQUEST` 请求切换键盘布局。
- `Steam.h` 解析游戏库和安装清单。规则优先级为 Steam 黑名单 → 手动应用规则 → Steam 默认规则。
- `Runtime.h` 为单文件版加载系统 Windows App Runtime。

手动规则按 EXE 文件名匹配，路径只用于读取图标。共享同一键盘布局的输入法无法单独区分。

## 测试

两个构建脚本都会运行 `tests.cpp` 的模拟测试。以下集成测试依赖本机 Steam 游戏库，按需运行。

- `.\build\tests.exe --scan` 检查 Steam 目录匹配。测试中的 Fallout 76 路径需与本机一致。
- `.\test-view.cmd` 编译界面测试。先开启 Steam 识别，确认库中有 Fallout 76，再从 `build\` 目录运行 `.\view-test.exe`。查看该目录的 `view-test.log` 核对展开、搜索、黑名单和窗口尺寸。
