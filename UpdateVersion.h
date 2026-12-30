#pragma once
#include <array>
#include <string_view>
namespace updates {
inline constexpr wchar_t version[]=L"v1.2.0";
using Version=std::array<int,3>;
inline Version parse(std::wstring_view s){
    if(s.empty()||s.front()!=L'v')return {};
    s.remove_prefix(1);
    Version v{};
    for(int i=0;i<3;++i){
        auto end=s.find(L'.');
        if((end==s.npos)!=(i==2))return {};
        auto part=s.substr(0,end);
        if(part.empty()||part.size()>6||(part.size()>1&&part.front()==L'0'))return {};
        for(auto c:part){
            if(c<L'0'||c>L'9')return {};
            v[i]=10*v[i]+int(c-L'0');
        }
        if(i<2)s.remove_prefix(end+1);
    }
    return v;
}
inline bool due(long long now,long long later){
    return now>=later||later-now>86400;
}
}
