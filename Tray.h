#pragma once
#include "Guard.h"
#include <shellapi.h>
#include <shlobj.h>
#include <commdlg.h>
#include <filesystem>
#include <fstream>
#include <functional>
namespace fs=std::filesystem;
inline Guard guard;
inline HWND panel=nullptr,listener=nullptr;
inline HWINEVENTHOOK eventHook=nullptr;
inline NOTIFYICONDATAW icon{sizeof(icon)};
inline UINT trayCreated;
inline std::function<void()> refresh;
inline fs::path configPath;
inline constexpr UINT trayMsg=WM_APP+1,showMsg=WM_APP+2,focusMsg=WM_APP+3;
inline void initConfig(){
#ifdef DUMBIME_SHARED
    PWSTR local=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local)))throw std::runtime_error("LocalAppData");
    auto folder=fs::path(local)/L"DumbIME";
    CoTaskMemFree(local);
    fs::create_directories(folder);
    configPath=folder/L"DumbIME.ini";
#else
    wchar_t path[32768]{};
    GetModuleFileNameW(nullptr,path,32768);
    configPath=fs::path(path).parent_path()/L"DumbIME.ini";
#endif
    if(!fs::exists(configPath)){
        std::ofstream out(configPath,std::ios::binary);
        out.write("\xff\xfe",2);
        if(!out) throw std::runtime_error("config");
        return;
    }
    wchar_t language[32]{};
    GetPrivateProfileStringW(L"UI",L"Language",L"auto",language,32,configPath.c_str());
    lang::selectCode(language);
    auto num=[](PCWSTR k,int def){return GetPrivateProfileIntW(L"Guard",k,def,configPath.c_str());};
    guard.enabled=num(L"Enabled",1)!=0;
    guard.library.enabled=num(L"Steam",0)!=0;
    guard.automatic.layout=num(L"SteamLayout",defaultId);
    guard.automatic.fixed=num(L"SteamFixed",1)!=0;
    wchar_t ids[32768]{};
    GetPrivateProfileStringW(L"Steam",L"Excluded",L"",ids,32768,configPath.c_str());
    std::wistringstream list(ids);
    for(wstring id;list>>id;)guard.library.blocked.insert(id);
    if(guard.library.enabled)guard.library.scan();
    auto count=std::min(256u,num(L"Count",257));
    if(num(L"Count",257)>256) return;
    guard.targets.clear();
    for(unsigned j=0;j<count;j++){
        wchar_t v[512]{};
        GetPrivateProfileStringW(L"Programs",std::to_wstring(j).c_str(),L"",v,512,configPath.c_str());
        if(*v && !guard.matches(v)){
            auto key=std::to_wstring(j);
            DWORD layout=GetPrivateProfileIntW(L"Layouts",key.c_str(),defaultId,configPath.c_str());
            bool fixed=GetPrivateProfileIntW(L"Fixed",key.c_str(),1,configPath.c_str())!=0;
            guard.targets.emplace_back(v,layout,fixed);
            wchar_t savedPath[32768]{};
            GetPrivateProfileStringW(L"IconPaths",key.c_str(),L"",savedPath,32768,configPath.c_str());
            if(same(basenameOf(savedPath),v))guard.targets.back().path=savedPath;
        }
    }
}
inline void save(){
    auto put=[](PCWSTR section,wstring k,wstring v){
        return WritePrivateProfileStringW(section,k.c_str(),v.c_str(),configPath.c_str())!=0;
    };
    bool ok=put(L"Guard",L"Enabled",guard.enabled?L"1":L"0");
    ok&=put(L"Guard",L"Steam",guard.library.enabled?L"1":L"0");
    ok&=put(L"Guard",L"SteamLayout",std::to_wstring(guard.automatic.layout));
    ok&=put(L"Guard",L"SteamFixed",guard.automatic.fixed?L"1":L"0");
    wstring ids;
    for(auto& id:guard.library.blocked)ids+=id+L" ";
    ok&=put(L"Steam",L"Excluded",ids);
    ok&=WritePrivateProfileStringW(L"IconPaths",nullptr,nullptr,configPath.c_str())!=0;
    for(unsigned i=0;i<guard.targets.size();++i){
        auto key=std::to_wstring(i);
        auto& item=guard.targets[i];
        ok&=put(L"Programs",key,item.name);if(!item.path.empty())ok&=put(L"IconPaths",key,item.path);
        ok&=put(L"Layouts",key,std::to_wstring(item.layout));
        ok&=put(L"Fixed",key,item.fixed?L"1":L"0");
    }
    ok&=put(L"Guard",L"Count",std::to_wstring(guard.targets.size()));
    if(!ok) MessageBoxW(panel,tr(L"saveError"),L"DumbIME",MB_OK);
}
inline void reveal(){
    ShowWindow(panel,SW_RESTORE);SetForegroundWindow(panel);
}
inline void update(){
    auto old=guard.status;
    guard.tick(GetForegroundWindow());
    if(old!=guard.status && refresh) refresh();
}
inline void resetGuard(){
    guard.leave(GetForegroundWindow());save();update();refresh();
}
inline void CALLBACK focusChange(HWINEVENTHOOK,DWORD,HWND,LONG,LONG,DWORD,DWORD){
    PostMessageW(listener,focusMsg,0,0);
}
inline void exitGuard(){
    KillTimer(listener,1);
    if(eventHook) UnhookWinEvent(eventHook);
    guard.leave(nullptr);
    Shell_NotifyIconW(NIM_DELETE,&icon);
    DestroyWindow(listener);
    PostMessageW(panel,WM_CLOSE,0,0);
}
inline LRESULT CALLBACK trayProc(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(trayCreated && msg==trayCreated){Shell_NotifyIconW(NIM_ADD,&icon);return 0;}
    switch(msg){
    case WM_TIMER:case focusMsg:update();return 0;
    case showMsg:reveal();return 0;
    case WM_ENDSESSION:if(w)guard.leave(nullptr);return 0;
    case trayMsg:
        if(l==WM_LBUTTONUP) reveal();
        if(l==WM_RBUTTONUP){
            HMENU menu=CreatePopupMenu();
            AppendMenuW(menu,MF_STRING,1,tr(L"open"));
            AppendMenuW(menu,MF_STRING,2,guard.enabled?tr(L"pause"):tr(L"resume"));
            AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
            AppendMenuW(menu,MF_STRING,3,tr(L"quit"));
            POINT pt{};GetCursorPos(&pt);SetForegroundWindow(h);
            int cmd=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,h,nullptr);
            DestroyMenu(menu);PostMessageW(h,WM_NULL,0,0);
            if(cmd==1) reveal();
            if(cmd==2){guard.enabled=!guard.enabled;resetGuard();}
            if(cmd==3)exitGuard();
        }return 0;
    }
    return DefWindowProcW(h,msg,w,l);
}
inline void setupTray(){
    WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=trayProc;
    wc.lpszClassName=L"DumbIME.Tray.v1";RegisterClassW(&wc);
    listener=CreateWindowW(wc.lpszClassName,L"DumbIME.Tray",WS_POPUP,0,0,0,0,nullptr,nullptr,wc.hInstance,nullptr);
    if(!listener) throw std::runtime_error("listener");
    trayCreated=RegisterWindowMessageW(L"TaskbarCreated");
    icon.hWnd=listener;icon.uID=1;icon.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;icon.uCallbackMessage=trayMsg;
    int pixels=GetSystemMetricsForDpi(SM_CXSMICON,GetDpiForWindow(panel));
    icon.hIcon=(HICON)LoadImageW(wc.hInstance,MAKEINTRESOURCE(101),IMAGE_ICON,pixels,pixels,LR_SHARED);
    if(!icon.hIcon) icon.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
    if(!Shell_NotifyIconW(NIM_ADD,&icon))throw std::runtime_error("tray");
    eventHook=SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,nullptr,focusChange,0,0,WINEVENT_OUTOFCONTEXT);
    SetTimer(listener,1,450,nullptr);
    update();
}
inline wstring pick(){
    wchar_t path[32768]{};
    OPENFILENAMEW dlg{sizeof dlg};dlg.hwndOwner=panel;
    dlg.lpstrFilter=lang::filter();dlg.lpstrFile=path;dlg.nMaxFile=32768;
    dlg.lpstrTitle=tr(L"pick");dlg.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
    return GetOpenFileNameW(&dlg)?wstring(path):L"";
}
