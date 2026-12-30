@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
if not exist release mkdir release
if not exist deps\include\MddBootstrap.h exit /b 2
if not defined VSCMD_VER call "D:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
if not exist build\gen\winrt\Microsoft.UI.Xaml.Controls.h (
 "%ProgramFiles(x86)%\Windows Kits\10\bin\10.0.26100.0\x64\cppwinrt.exe" -in sdk -in deps\lib\Microsoft.Web.WebView2.Core.winmd -in deps\lib\uap10.0 -in deps\lib\uap10.0.18362 -include Microsoft. -out build\gen || exit /b 1
)
rc.exe /nologo /fo build\DumbIME.res DumbIME.rc || exit /b 1
cl /nologo /std:c++20 /utf-8 /EHsc /bigobj /O1 /GL /Gw /Gy /MT /DNDEBUG /DDUMBIME_SHARED /DUNICODE /D_UNICODE /DNOMINMAX /Ibuild\gen /Ideps\include /Fobuild\release.obj main.cpp build\DumbIME.res /Febuild\DumbIME-release.exe /link /LTCG /OPT:REF /OPT:ICF /INCREMENTAL:NO /subsystem:windows windowsapp.lib user32.lib shell32.lib uuid.lib ole32.lib comdlg32.lib advapi32.lib /MANIFEST:EMBED /MANIFESTINPUT:DumbIME.manifest
if errorlevel 1 exit /b 1
cl /nologo /std:c++20 /utf-8 /EHsc /MT /DUNICODE /D_UNICODE /DNOMINMAX /Fobuild\ tests.cpp /Febuild\tests.exe /link user32.lib advapi32.lib || exit /b 1
build\tests.exe || exit /b 1
if /I not "%~1"=="stage" copy /Y build\DumbIME-release.exe release\DumbIME.exe || exit /b 1





