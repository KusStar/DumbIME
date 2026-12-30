#include <windows.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cassert>
#include <iostream>
// Simulated Windows input state. The real executable name is read from this process.
static HWND game=(HWND)1, other=(HWND)2, active=game;
static HKL cn=(HKL)0x8040804, en=(HKL)0x4090409, layout=cn;
static int requests=0;
static bool deny=false;
static DWORD threadFor(HWND h,DWORD* p){ if(p)*p=h==game?GetCurrentProcessId():0;return h==game?1:2; }
static int layouts(int n,HKL* dst){if(n){dst[0]=cn;dst[1]=en;}return 2;}
static BOOL post(HWND,UINT m,WPARAM,LPARAM l){assert(m==WM_INPUTLANGCHANGEREQUEST);++requests;if(deny)return FALSE;layout=(HKL)l;return TRUE;}
#define GetForegroundWindow() active
#define GetWindowThreadProcessId threadFor
#define GetKeyboardLayout(t) layout
#define GetKeyboardLayoutList layouts
#define PostMessageW post
#define SystemParametersInfoW(a,b,c,d) FALSE
#define GetGUIThreadInfo(a,b) FALSE
#include "Guard.h"
#include "UpdateVersion.h"
int main(int argc,char** argv){
    using updates::parse;
    assert(parse(L"v1.10.0")>parse(L"v1.9.9"));
    assert(parse(L"v2.0.0")>parse(L"v1.99.99"));
    assert(parse(updates::version)>updates::Version{});
    for(auto s:{L"v9.1",L"v2.3.4-beta",L"v2.3.4/",L"v4..2",L"v4.1.2.3",L"v000.1.0"})
        assert(parse(s)==updates::Version{});
    assert(!updates::due(1000,87400)&&updates::due(87400,87400));
    std::cout<<"PASS: update versions and reminders\n";
 assert(lang::detect(0x804)==1 && lang::detect(0x404)==2 && lang::detect(0xc04)==2);
 assert(lang::detect(0x409)==3 && lang::detect(0x411)==4 && lang::detect(0x407)==3);
 for(int i=1;i<=4;++i){
    lang::selectCode(lang::codes[i]);assert(lang::choice==i);
    for(auto const& row:lang::table)assert(*tr(row.key) && lang::markup(L"@"+wstring(row.key)+L"@")==row.labels[i-1]);
    assert(lang::counts(L"stats",2,40).find(L"40")!=wstring::npos);
    assert(available()[1].label==tr(L"us"));
 }
 lang::selectCode(L"invalid");assert(lang::choice==0);
 std::cout<<"PASS: locale detection, fallback, translations, layouts\n";
 Guard b;
 b.library.games.push_back({L"1151340",L"Fallout 76",L"D:\\Games\\Fallout76\\"});
 wstring exe=L"d:\\games\\fallout76\\bin\\App.exe";
 assert(!b.choose(exe));
 b.library.enabled=true;
 assert(b.choose(exe)==&b.automatic && b.automatic.fixed && b.automatic.layout==defaultId);
 assert(!b.choose(L"D:\\Games\\Fallout76-alt\\App.exe"));
 b.targets.emplace_back(L"App.exe",0x08040804,false);
 assert(b.choose(exe)==&b.targets.front());
 b.library.blocked.insert(L"1151340");
 assert(!b.choose(exe) && b.choose(L"C:\\Apps\\App.exe"));
 b.library.enabled=false;assert(b.choose(exe));
 std::cout<<"PASS: Steam opt-in, directory boundary, manual override, blacklist\n";
 if(argc>1 && std::string(argv[1])=="--scan"){
    b.library.enabled=true;b.library.scan();
    std::cout<<"Libraries: "<<b.library.folders<<", games: "<<b.library.games.size()<<std::endl;
    auto found=b.library.match(L"D:\\Games\\Steam\\steamapps\\common\\Fallout76\\Fallout76.exe");
    if(!found || found->id!=L"1151340")return 2;
    std::cout<<"Fallout 76 matched 1151340\n";
 }
 Guard g; assert(g.targets.empty());g.targets.emplace_back(L"Fallout76.exe");assert(g.targets[0].fixed && g.targets[0].layout==defaultId);
 assert(g.matches(L"FALLOUT76.EXE") && !g.matches(L"Fallout76.exe.bak"));
 g.tick(game);assert(!requests);
 g.leave(nullptr);g.targets.clear();g.targets.emplace_back(basenameOf(processPath(GetCurrentProcessId())));
 g.tick(game);assert(layout==en && requests==1);
 g.tick(game);assert(requests==1);
 layout=cn;g.tick(game);assert(layout==en && requests==2);
 active=other;g.tick(other);assert(layout==cn);
  g.targets[0].layout=0x08040804;layout=en;active=game;g.tick(game);assert(layout==cn);
 active=other;g.tick(other);assert(layout==en);
 g.targets[0].layout=0x12345678;active=game;g.tick(game);assert(layout==en && !g.desired);
 g.leave(nullptr);layout=cn;g.targets[0].layout=defaultId;
 g.targets[0].fixed=false;active=game;g.tick(game);g.tick(game);layout=cn;g.tick(game);assert(layout==cn);
 g.leave(nullptr);g.enabled=false;g.tick(game);assert(layout==cn);
 g.enabled=true;deny=true;g.tick(game);assert(layout==cn);int past=requests;
 for(int i=0;i<10;i++)g.tick(game);assert(requests==past);
 std::cout<<"PASS: default, Chinese, unavailable, match, ignore, switch, lock, restore, manual, pause, denied\n";
}
