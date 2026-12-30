#pragma once
#include <windows.h>
#include <string>
#include <string_view>
namespace lang {
inline int choice=0;
inline constexpr PCWSTR codes[]={L"auto",L"zh-Hans",L"zh-Hant",L"en",L"ja"};
inline constexpr PCWSTR names[]={L"",L"简体中文",L"繁體中文",L"English",L"日本語"};
inline int detect(LANGID id){
    if(PRIMARYLANGID(id)==LANG_JAPANESE)return 4;
    if(PRIMARYLANGID(id)!=LANG_CHINESE)return 3;
    auto sub=SUBLANGID(id);
    return sub==1||sub==3||sub==5||sub==31?2:1;
}
inline int current(){return choice?choice:detect(GetUserDefaultUILanguage());}
inline void selectCode(std::wstring_view value){
    choice=0;for(int i=1;i<5;++i)if(value==codes[i])choice=i;
}
struct Entry {PCWSTR key;PCWSTR labels[4];};
inline constexpr Entry table[]={
    {L"updateTitle",{L"发现新版本",L"有可用更新",L"Update available",L"新しいバージョン"}},
    {L"download",{L"下载更新",L"下載更新",L"Download update",L"ダウンロード"}},
    {L"later",{L"下次再说",L"稍後提醒",L"Remind me later",L"後で通知"}},
    {L"updateHint",{L"下载后，从托盘退出并替换 DumbIME.exe。",L"下載後，從系統匣結束程式並替換 DumbIME.exe。",L"After downloading, quit from the system tray and replace DumbIME.exe.",L"ダウンロード後、タスクトレイから終了し、DumbIME.exe を置き換えてください。"}},
    {L"system",{L"跟随系统", L"系統預設", L"System", L"システム"}},
    {L"language",{L"界面语言", L"介面語言", L"Display language", L"表示言語"}},
    {L"title",{L"自动切换输入法", L"自動切換輸入法", L"Auto-switch layouts", L"入力方式の自動切替"}},
    {L"steam",{L"自动识别 Steam 游戏", L"自動辨識 Steam 遊戲", L"Detect Steam games", L"Steam ゲームを自動検出"}},
    {L"expand",{L"展开或收起 Steam 游戏列表", L"展開或收合 Steam 遊戲清單", L"Show or hide Steam games", L"Steam ゲーム一覧の表示切替"}},
    {L"layout",{L"Steam 输入法", L"Steam 輸入法", L"Steam layout", L"Steam の入力方式"}},
    {L"lock",{L"固定输入法", L"固定輸入法", L"Lock layout", L"入力方式を固定"}},
    {L"blacklist",{L"黑名单", L"排除清單", L"Exclude", L"除外"}},
    {L"search",{L"搜索游戏", L"搜尋遊戲", L"Search games", L"ゲームを検索"}},
    {L"rescan",{L"刷新游戏库", L"重新整理遊戲庫", L"Refresh library", L"ライブラリを更新"}},
    {L"add",{L"＋  添加应用", L"＋  新增應用程式", L"＋  Add app", L"＋  アプリを追加"}},
    {L"missing",{L"未安装美式键盘", L"未安裝美式鍵盤", L"US keyboard missing", L"米国配列なし"}},
    {L"choose",{L"请重新选择", L"請重新選擇", L"Choose a layout", L"再選択"}},
    {L"locked",{L"已固定，点击改为仅切换一次", L"已固定，按一下改為只切換一次", L"Locked. Click to switch only on focus.", L"固定中。クリックで切替時のみ適用"}},
    {L"once",{L"仅切换一次，点击固定输入法", L"只切換一次，按一下固定輸入法", L"Switch on focus. Click to lock.", L"切替時のみ適用。クリックで固定"}},
    {L"target",{L"切换到的输入法", L"切換至的輸入法", L"Target layout", L"切替先の入力方式"}},
    {L"remove",{L"移除", L"移除", L"Remove", L"削除"}},
    {L"duplicate",{L"该应用已添加或列表已满。", L"已新增此應用程式或清單已滿。", L"This app is already listed or the list is full.", L"登録済みか、リストがいっぱいです。"}},
    {L"include",{L"移出黑名单", L"從排除清單移除", L"Remove from exclusions", L"除外を解除"}},
    {L"exclude",{L"加入黑名单", L"加入排除清單", L"Exclude this game", L"このゲームを除外"}},
    {L"none",{L"没有找到匹配的游戏", L"找不到相符的遊戲", L"No matching games", L"該当するゲームはありません"}},
    {L"check",{L"勾选要排除的游戏", L"勾選要排除的遊戲", L"Select games to exclude", L"除外するゲームを選択"}},
    {L"install",{L"请安装 Windows App Runtime 1.8 x64，或运行附带 WinUI 运行库的版本。", L"請安裝 Windows App Runtime 1.8 x64，或使用內含執行階段的版本。", L"Install Windows App Runtime 1.8 x64 or use the self-contained build.", L"Windows App Runtime 1.8 x64 をインストールするか、ランタイム同梱版を使用してください。"}},
    {L"init",{L"DumbIME 初始化失败", L"DumbIME 初始化失敗", L"DumbIME initialization failed", L"DumbIME の初期化に失敗しました"}},
    {L"start",{L"DumbIME 启动失败", L"DumbIME 啟動失敗", L"DumbIME failed to start", L"DumbIME の起動に失敗しました"}},
    {L"saveError",{L"无法保存设置，请检查配置目录写入权限。", L"無法儲存設定，請檢查資料夾寫入權限。", L"Cannot save settings. Check folder permissions.", L"設定を保存できません。フォルダーの権限を確認してください。"}},
    {L"open",{L"打开 DumbIME", L"開啟 DumbIME", L"Open DumbIME", L"DumbIME を開く"}},
    {L"pause",{L"暂停自动切换", L"暫停自動切換", L"Pause switching", L"自動切替を一時停止"}},
    {L"resume",{L"恢复自动切换", L"繼續自動切換", L"Resume switching", L"自動切替を再開"}},
    {L"quit",{L"退出", L"結束", L"Quit", L"終了"}},
    {L"pick",{L"选择要自动切换输入法的应用", L"選擇要自動切換輸入法的應用程式", L"Choose an app", L"アプリを選択"}},
    {L"us",{L"英文（美国）", L"英文（美國）", L"English (US)", L"英語（米国）"}},
    {L"chinese",{L"中文（简体）", L"中文（簡體）", L"Chinese (Simplified)", L"中国語（簡体字）"}},
    {L"other",{L"其他布局", L"其他配置", L"Other layout", L"その他"}},
    {L"paused",{L"自动切换已暂停", L"自動切換已暫停", L"Switching paused", L"自動切替を一時停止中"}},
    {L"idle",{L"自动切换已开启", L"自動切換已啟用", L"Auto-switching enabled", L"自動切替が有効です"}},
    {L"restore",{L"恢复失败，请检查程序权限", L"還原失敗，請檢查權限", L"Cannot restore layout. Check permissions.", L"復元できません。権限を確認してください"}},
    {L"unavailable",{L"所选输入法不可用，请重新选择", L"所選輸入法無法使用，請重新選擇", L"Layout unavailable. Choose another layout.", L"別の入力方式を選択してください"}},
    {L"manual",{L" — 保留手动切换", L" — 保留手動切換", L" — Manual selection", L" — 手動設定"}},
    {L"failure",{L"切换失败，请检查应用与 DumbIME的权限", L"切換失敗，請檢查應用程式與 DumbIME 的權限", L"Switch failed. Check app permissions.", L"切り替えできません。権限を確認してください"}},
    {L"switching",{L" — 正在切换", L" — 切換中", L" — Switching", L" — 切替中"}},
    {L"denied",{L"切换被拒绝，请检查应用与 DumbIME的权限", L"切換遭拒，請檢查應用程式與 DumbIME 的權限", L"Switch denied. Check app permissions.", L"切替が拒否されました。権限を確認してください"}},
    {L"stats",{L"{0} 个游戏库，{1} 个游戏", L"{0} 個遊戲庫，{1} 款遊戲", L"Libraries {0}, games {1}", L"ライブラリ {0}、ゲーム {1}"}},
    {L"blocked",{L"已排除 {0} 个游戏", L"已排除 {0} 款遊戲", L"Excluded games: {0}", L"除外したゲーム {0}"}},
};
inline PCWSTR tr(std::wstring_view key){
    for(auto& row:table)if(key==row.key)return row.labels[current()-1];
    return L"?";
}
inline std::wstring counts(PCWSTR key,size_t first,size_t second=0){
    std::wstring s=tr(key);
    s.replace(s.find(L"{0}"),3,std::to_wstring(first));
    if(auto pos=s.find(L"{1}");pos!=std::wstring::npos)s.replace(pos,3,std::to_wstring(second));
    return s;
}
inline std::wstring markup(std::wstring s){
    auto idx=current()-1;
    for(auto& row:table){
        auto token=L"@"+std::wstring(row.key)+L"@";
        for(auto pos=s.find(token);pos!=std::wstring::npos;pos=s.find(token))
            s.replace(pos,token.size(),row.labels[idx]);
    }
    return s;
}
inline PCWSTR filter(){
    switch(current()){
    case 1:return L"应用程序 (*.exe)\0*.exe\0\0";
    case 2:return L"應用程式 (*.exe)\0*.exe\0\0";
    case 4:return L"アプリ (*.exe)\0*.exe\0\0";
    default:return L"Applications (*.exe)\0*.exe\0\0";
    }
}
}
using lang::tr;
