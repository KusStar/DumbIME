# DumbIME

## 单文件 Release（推荐）

运行 release\DumbIME.exe。只需分发这个 EXE。目标环境为 Windows 11 x64 及已注册的 Windows App Runtime 1.8 x64。程序也会尝试 1.7 和 1.6。本机实测为 1.8。配置位于 %LOCALAPPDATA%\DumbIME\DumbIME.ini。程序直接使用系统运行库，不解包 DLL。

用 release.cmd 编译并运行模拟测试。更新前从托盘退出旧版。源文件与自带运行库的版本共用，发布版使用 /O1 /GL /Gy /Gw /LTCG /OPT:REF /OPT:ICF /MT 和 NDEBUG。

## 自带运行库的备用版本
Windows x64，C++20、C++/WinRT 和 WinUI 3。直接运行 bin\DumbIME.exe，保留 bin 内的配套运行库。无需 Steam、xScal 或 AutoHotkey。未设置开机启动。

点击“添加应用”选择 EXE。每个应用可单独选择 Windows 已加载的键盘布局，默认固定为英文（美国）。点击锁图标切换模式。锁定时持续保持所选输入法，解锁时只在进入应用时切换一次。离开应用时尝试恢复原布局。同名 EXE 共用规则。没有配置时列表为空。旧版应用列表自动保留，未设置过独立规则的应用默认固定英文。更换输入法后可重启 DumbIME 刷新列表。不同输入法若共享同一 Windows 键盘布局，无法分别指定。

左键托盘图标显示窗口，右键暂停或退出。自带运行库版设置保存在 bin\DumbIME.ini。关闭窗口保留后台保护。

## 本机编译

先退出托盘程序。使用 Visual Studio 2026 x64 C++ 工具及 Windows SDK 10.0.26100.0。首次获取依赖运行 pwsh -File .\prepare.ps1，然后执行 .\release.cmd 构建单文件版，或执行 .\build.cmd 构建自带运行库的版本。deps 目录不随仓库提交。其他机器可使用 x64 Native Tools 命令行或调整脚本中的 VS 路径。build 保存生成文件和模拟测试，bin 为可运行目录。



## Steam 游戏

Steam 行左侧开关默认关闭。可用下拉框选择输入法，点击锁图标切换是否固定。开启后从本机 Steam 的 libraryfolders.vdf 和 appmanifest_*.acf 读取可访问的安装目录，覆盖游戏子目录。启动、开启开关和点击“黑名单 → 刷新游戏库”时扫描。Steam 中安装的软件或游戏目录内的启动器也可能匹配。

优先级从高到低为 Steam 黑名单、单独设置、Steam 行设置。黑名单按 App ID 保存在本地，搜索可用游戏名、安装目录或 App ID，取消勾选即可移出。关闭 Steam 识别时只使用单独设置。运行 build\tests.exe --scan 可在本机验证 Fallout 76 的匹配。

图标优先读取本机 Steam 游戏库缓存或手动选择的 EXE。新增规则把可执行文件路径保存在 [IconPaths]，仅用于读取图标，匹配方式仍为文件名。旧规则无法识别图标时可移除并重新添加。
展开 Steam 列表后，点游戏右侧的禁止图标可加入或移出黑名单。高亮且游戏名变暗表示已排除。搜索结果也支持同样的操作。
