#pragma once
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <set>
namespace steam {
namespace fs=std::filesystem;
struct Game{wstring id,title,folder;};
inline wstring decode(std::string const& s){
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.c_str(),-1,nullptr,0);
    if(!n)return {};
    wstring v(n,0);MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.c_str(),-1,v.data(),n);v.pop_back();return v;
}
inline fs::path root(){
    wchar_t buf[2048]{};DWORD len=sizeof buf;
    if(!RegGetValueW(HKEY_CURRENT_USER,L"Software\\Valve\\Steam",L"SteamPath",RRF_RT_REG_SZ,nullptr,buf,&len))return buf;
    len=sizeof buf;
    if(!RegGetValueW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Valve\\Steam",L"InstallPath",RRF_RT_REG_SZ|RRF_SUBKEY_WOW6432KEY,nullptr,buf,&len))return buf;
    return {};
}
struct Library {
    bool enabled=false;
    unsigned folders=0;
    std::vector<Game> games;
    std::set<wstring> blocked;
    void scan(fs::path base=root()){
        games.clear();folders=0;
        if(!base.is_absolute())return;
        std::vector<fs::path> paths{base};
        std::ifstream vdf(base/L"steamapps/libraryfolders.vdf");
        std::string line,key,value;
        while(std::getline(vdf,line)){
            std::istringstream row(line);
            if(row>>std::quoted(key)>>std::quoted(value) && key=="path")paths.emplace_back(decode(value));
        }
        std::vector<wstring> seen;
        for(auto const& dir:paths){
            if(!dir.is_absolute())continue;
            auto apps=(dir/L"steamapps").lexically_normal();
            if(std::any_of(seen.begin(),seen.end(),[&](auto& path){return same(path,apps.wstring());}))continue;
            seen.push_back(apps.wstring());
            std::error_code ec;
            fs::directory_iterator it(apps,ec);
            if(ec)continue;
            ++folders;
            for(;it!=fs::directory_iterator{}&&!ec;it.increment(ec)){
                auto file=it->path();
                if(file.extension()!=L".acf"||!file.stem().wstring().starts_with(L"appmanifest_"))continue;
                auto id=file.stem().wstring().substr(12);
                if(id.empty()||id.find_first_not_of(L"0123456789")!=wstring::npos||id==L"228980")continue;
                std::ifstream acf(file);wstring title,folder;
                while(std::getline(acf,line)){
                    std::istringstream row(line);
                    if(!(row>>std::quoted(key)>>std::quoted(value)))continue;
                    if(key=="name")title=decode(value);
                    if(key=="installdir"){folder=decode(value);break;}
                }
                if(folder.empty()||folder.find_first_of(L"/\\:")!=wstring::npos||folder==L"."||folder==L"..")continue;
                auto path=apps/L"common"/folder;
                std::error_code err;
                if(fs::is_directory(path,err)) games.push_back({id,title.empty()?folder:title,path.wstring()+L"\\"});
            }
        }
        std::sort(games.begin(),games.end(),[](auto& a,auto& b){return a.title<b.title;});
    }
    Game const* match(wstring const& path)const{
        if(enabled)for(auto const& game:games)
            if(path.size()>game.folder.size()&&CompareStringOrdinal(path.data(),int(game.folder.size()),game.folder.data(),int(game.folder.size()),TRUE)==CSTR_EQUAL)return &game;
        return nullptr;
    }
};
}
