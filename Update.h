#pragma once
#include "UpdateVersion.h"
#include <winrt/Windows.Web.Http.h>
#include <winrt/Windows.Web.Http.Headers.h>
#include <winrt/Windows.Data.Json.h>
#include <ctime>
namespace updates {
using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;
inline hstring latest(){
    using namespace Windows::Web::Http;
    HttpClient client;
    client.DefaultRequestHeaders().UserAgent().ParseAdd(L"DumbIME/1.2.0");
    auto op=client.GetStringAsync(Windows::Foundation::Uri(L"https://api.github.com/repos/KusStar/DumbIME/releases/latest"));
    if(op.wait_for(std::chrono::seconds(10))!=Windows::Foundation::AsyncStatus::Completed){
        op.Cancel();return {};
    }
    auto data=Windows::Data::Json::JsonObject::Parse(op.GetResults());
    if(data.GetNamedBoolean(L"draft")||data.GetNamedBoolean(L"prerelease"))return {};
    for(auto const& item:data.GetNamedArray(L"assets")){
        if(item.GetObject().GetNamedString(L"name")==L"DumbIME.exe")
            return data.GetNamedString(L"tag_name");
    }
    return {};
}
// Only prompt in the foreground. All shared state stays on the UI thread.
inline fire_and_forget check(Window window){
    static bool busy=false;
    static std::time_t next=0;
    static hstring pending;
    try{
        auto now=std::time(nullptr);
        if(busy||GetForegroundWindow()!=panel||!due(now,GetPrivateProfileIntW(L"Updates",L"Later",0,configPath.c_str())))co_return;
        if(pending.empty()){
            if(now<next)co_return;
            busy=true;
            next=now+3600;
            apartment_context ui;
            co_await resume_background();
            hstring tag;
            try{tag=latest();}catch(...){}
            co_await ui;
            busy=false;
            if(parse(tag)<=parse(version))co_return;
            pending=tag;
        }
        if(GetForegroundWindow()!=panel||!IsWindowVisible(panel))co_return;
        busy=true;
        ContentDialog prompt;
        prompt.XamlRoot(window.Content().XamlRoot());
        prompt.Title(box_value(hstring(tr(L"updateTitle"))+L" "+pending));
        prompt.Content(box_value(hstring(version)+L" → "+pending+L"\n"+tr(L"updateHint")));
        prompt.PrimaryButtonText(tr(L"download"));
        prompt.CloseButtonText(tr(L"later"));
        auto result=co_await prompt.ShowAsync();
        if(result==ContentDialogResult::Primary){
            auto url=L"https://github.com/KusStar/DumbIME/releases/download/"+pending+L"/DumbIME.exe";
            if((INT_PTR)ShellExecuteW(panel,L"open",url.c_str(),nullptr,nullptr,SW_SHOWNORMAL)<=32)
                MessageBoxW(panel,url.c_str(),tr(L"download"),MB_OK|MB_ICONWARNING);
        }else{
            next=std::time(nullptr)+86400;
            WritePrivateProfileStringW(L"Updates",L"Later",std::to_wstring(next).c_str(),configPath.c_str());
        }
        pending.clear();
    }catch(...){}
    busy=false;
}
}
