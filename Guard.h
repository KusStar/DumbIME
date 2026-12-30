#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <algorithm>
using std::wstring;
inline bool same(wstring const& a,wstring const& b) {
    return CompareStringOrdinal(a.c_str(),-1,b.c_str(),-1,TRUE)==CSTR_EQUAL;
}
inline wstring basenameOf(wstring const& path) {
    return path.substr(path.find_last_of(L"\\/")+1);
}
#include "Steam.h"
inline wstring processPath(DWORD pid) {
    HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!h) return {};
    DWORD len=32768; wstring path(len,L'\0');
    BOOL ok=QueryFullProcessImageNameW(h,0,path.data(),&len);
    CloseHandle(h);
    if(!ok) return {};
    path.resize(len); return path;
}
struct Layout {
    HKL h;
    DWORD id;
    wstring label;
};
inline std::vector<Layout> available(){
    int n=GetKeyboardLayoutList(0,nullptr);
    std::vector<Layout> out;
    if(n<1)return out;
    std::vector<HKL> keys(n);
    n=GetKeyboardLayoutList(n,keys.data());
    for(int i=0;i<n;i++){
        auto id=static_cast<DWORD>(reinterpret_cast<ULONG_PTR>(keys[i]));
        wchar_t label[128]{};
        auto lang=LOWORD(id);
        GetLocaleInfoW(MAKELCID(lang,SORT_DEFAULT),LOCALE_SLOCALIZEDDISPLAYNAME,label,128);
        wstring title=id==0x04090409 ? L"英文（美国）" : id==0x08040804 ? L"中文（简体）" : *label?label:L"其他布局";
        if(HIWORD(id)!=lang || !*label) {
            wchar_t hex[12]{};
            swprintf_s(hex,L" · %04X",unsigned(HIWORD(id)));
            title+=hex;
        }
        out.push_back({keys[i],id,title});
    }
    return out;
}
constexpr DWORD defaultId=0x04090409;
struct Rule {
    wstring name,path;
    DWORD layout=defaultId;
    bool fixed=true;
    Rule(wstring n,DWORD id=defaultId,bool f=true):name(std::move(n)),layout(id),fixed(f){}
};
inline HWND inputWindow(HWND window,DWORD thread) {
    GUITHREADINFO info{sizeof(info)};
    if(GetGUIThreadInfo(thread,&info) && info.hwndFocus &&
        GetWindowThreadProcessId(info.hwndFocus,nullptr)==thread) return info.hwndFocus;
    return window;
}
struct Guard {
    bool enabled=true,lock=true;
    std::vector<Rule> targets;
    HWND last=nullptr;
    DWORD tid=0,pid=0;
    HKL saved=nullptr,desired=nullptr;
    wstring app,status,label;
    Rule* find(wstring const& name){
        for(auto& item:targets)if(same(item.name,name))return &item;
        return nullptr;
    }
    steam::Library library;
    Rule automatic{L"Steam"};
    Rule* choose(wstring const& path){
        auto item=library.match(path);
        if(item && library.blocked.contains(item->id))return nullptr;
        if(auto manual=find(basenameOf(path)))return manual;
        return item?&automatic:nullptr;
    }
    ULONGLONG retry=0;
    unsigned attempts=0;
    bool matches(wstring const& name) const {
        return std::any_of(targets.begin(),targets.end(),[&](auto& t){return same(t.name,name);});
    }
    bool send(HWND h,HKL layout) {
        return PostMessageW(h,WM_INPUTLANGCHANGEREQUEST,0,reinterpret_cast<LPARAM>(layout))!=0;
    }
    bool leave(HWND next) {
        bool ok=true;
        if(saved && desired && saved!=desired) {
            DWORD id=0;
            if(GetWindowThreadProcessId(last,&id)==tid && id==pid && GetKeyboardLayout(tid)==desired)
                ok=send(inputWindow(last,tid),saved);
            // With shared layout, a foreground change may carry the selected layout into the next window.
            BOOL perThread=TRUE;
            if(next && next!=last && SystemParametersInfoW(SPI_GETTHREADLOCALINPUTSETTINGS,0,&perThread,0)
               && !perThread && GetForegroundWindow()==next) {
                DWORD nt=GetWindowThreadProcessId(next,nullptr);
                if(nt && nt!=tid && GetKeyboardLayout(nt)==desired) ok=send(inputWindow(next,nt),saved);
            }
        }
        saved=nullptr;last=nullptr;app.clear();tid=pid=0;attempts=0;retry=0;
        return ok;
    }
    void tick(HWND h) {
        if(!enabled){status=L"自动切换已暂停";return;}
        if(!h) return;
        DWORD p=0,t=GetWindowThreadProcessId(h,&p);
        if(!t) return;
        if(last!=h || tid!=t || pid!=p) {
            if(saved && tid==t && pid==p) last=h;
            else {
                bool restored=leave(h);
                last=h;tid=t;pid=p;
                auto path=processPath(p);auto name=basenameOf(path);auto rule=choose(path);
                if(!rule) {
                    status=restored ? L"打开或切换到下列应用时，自动切换输入法。" : L"恢复失败，请检查程序权限";
                    return;
                }
                app=name;lock=rule->fixed;desired=nullptr;label.clear();
                for(auto &item:available())if(item.id==rule->layout){
                    desired=item.h;label=item.label;break;
                }
                saved=GetKeyboardLayout(t);
            }
        }
        if(app.empty()) return;
        if(!desired || !saved) {status=L"所选输入法不可用，请重新选择";return;}
        if(GetKeyboardLayout(tid)==desired) {
            status=app+L"  ·  "+label;
            attempts=0;retry=0;
            if(!lock) attempts=4;
            return;
        }
        if(!lock && attempts==4) {status=app+L"  ·  保留手动切换";return;}
        if(attempts>=3) {status=L"切换失败，请检查应用与 DumbIME的权限";return;}
        if(GetTickCount64()<retry || GetForegroundWindow()!=h) return;
        ++attempts;retry=GetTickCount64()+450;
        if(send(inputWindow(h,tid),desired)) status=app+L"  ·  正在切换";
        else {attempts=3;status=L"切换被拒绝，请检查应用与 DumbIME的权限";}
    }
};



