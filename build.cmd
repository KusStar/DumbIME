@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
if not exist bin mkdir bin
if not exist deps\include\MddBootstrap.h exit /b 2
if not defined VSCMD_VER call "D:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
if not exist build\gen\winrt\Microsoft.UI.Xaml.Controls.h (
 "%ProgramFiles(x86)%\Windows Kits\10\bin\10.0.26100.0\x64\cppwinrt.exe" -in sdk -in deps\lib\Microsoft.Web.WebView2.Core.winmd -in deps\lib\uap10.0 -in deps\lib\uap10.0.18362 -include Microsoft. -out build\gen || exit /b 1
)
if not exist bin\Microsoft.UI.Xaml.dll tar -xf deps\tools\MSIX\win10-x64\Microsoft.WindowsAppRuntime.1.6.msix -C bin "*.dll" "*.pri" "*.mui" "Microsoft.UI.Xaml/*"
findstr /v /C:"<file name=\"\" " deps\manifests\Microsoft.WindowsAppSdk.Foundation.manifest > build\Foundation.manifest
rc.exe /nologo /fo build\DumbIME.res DumbIME.rc || exit /b 1
cl /nologo /std:c++20 /utf-8 /EHsc /bigobj /O1 /MT /DUNICODE /D_UNICODE /DNOMINMAX /Ibuild\gen /Ideps\include /Fobuild\ main.cpp build\DumbIME.res /Febuild\DumbIME.exe /link /subsystem:windows windowsapp.lib user32.lib shell32.lib ole32.lib comdlg32.lib advapi32.lib /MANIFEST:EMBED /MANIFESTINPUT:DumbIME.manifest /MANIFESTINPUT:deps\manifests\Microsoft.InteractiveExperiences.manifest /MANIFESTINPUT:build\Foundation.manifest /MANIFESTINPUT:deps\manifests\manifests\Microsoft.WindowsAppSdk.WinUI.manifest
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /utf-8 /EHsc /MT /DUNICODE /D_UNICODE /DNOMINMAX /Fobuild\ tests.cpp /Febuild\tests.exe /link user32.lib advapi32.lib || exit /b 1
build\tests.exe || exit /b 1
copy /Y build\DumbIME.exe bin\DumbIME.exe


