#pragma once
#include <wincodec.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Microsoft.UI.Xaml.Media.Imaging.h>
#include <map>
#include <memory>
#pragma comment(lib,"windowscodecs.lib")
namespace icons {
using Bitmap=Microsoft::UI::Xaml::Media::Imaging::WriteableBitmap;
struct Cache {
    com_ptr<IWICImagingFactory> factory;
    std::map<wstring,Bitmap> images;
    unsigned loaded=0;
    Bitmap convert(IWICBitmapSource* source){
        UINT w=0,h=0;
        check_hresult(source->GetSize(&w,&h));
        if(!w||w!=h||w>1024)return nullptr;
        com_ptr<IWICFormatConverter> cv;
        check_hresult(factory->CreateFormatConverter(cv.put()));
        check_hresult(cv->Initialize(source,GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
        Bitmap image(w,h);
        auto pixels=image.PixelBuffer();
        check_hresult(cv->CopyPixels(nullptr,w*4,pixels.Capacity(),pixels.data()));
        image.Invalidate();return image;
    }
    Bitmap fromExe(fs::path const& file){
        if(!file.is_absolute()||file.native().starts_with(L"\\\\")||!same(file.extension().wstring(),L".exe"))return nullptr;
        HICON handle=nullptr;
        ExtractIconExW(file.c_str(),0,&handle,nullptr,1);
        if(!handle)return nullptr;
        com_ptr<IWICBitmap> bitmap;
        HRESULT hr=factory->CreateBitmapFromHICON(handle,bitmap.put());
        DestroyIcon(handle);check_hresult(hr);
        return convert(bitmap.get());
    }
    Bitmap fromSteam(steam::Game const& g){
        auto base=steam::root();
        if(!base.empty()){
            auto dir=base/L"appcache/librarycache"/g.id;
            std::error_code ec;
            for(fs::directory_iterator it(dir,ec);!ec&&it!=fs::directory_iterator{};it.increment(ec)){
                auto path=it->path();
                if(path.extension()!=L".jpg"||path.stem().wstring().size()!=40)continue;
                com_ptr<IWICBitmapDecoder> decoder;com_ptr<IWICBitmapFrameDecode> frame;
                if(SUCCEEDED(factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,decoder.put()))&&
                   SUCCEEDED(decoder->GetFrame(0,frame.put()))){
                    auto bmp=convert(frame.get());if(bmp)return bmp;
                }
            }
        }
        fs::path folder(g.folder);
        auto name=folder.parent_path().filename().wstring();
        auto bmp=fromExe(folder/(name+L".exe"));
        if(!bmp)bmp=fromExe(folder/(g.title+L".exe"));
        return bmp;
    }
    Bitmap resolve(wstring const& key,steam::Game const* game, fs::path path){
        if(auto it=images.find(key);it!=images.end())return it->second;
        Bitmap result{nullptr};
        try{
            if(!factory)factory=create_instance<IWICImagingFactory>(CLSID_WICImagingFactory);
            if(game) result=fromSteam(*game);
            else {
                if(!path.is_absolute()){
                    wchar_t found[32768]{};
                    auto n=SearchPathW(L"C:\\Windows\\System32",path.c_str(),nullptr,32768,found,nullptr);
                    if(n&&n<32768)path=found;
                    else for(auto& entry:guard.library.games){
                        auto test=fs::path(entry.folder)/path.filename();
                        std::error_code ec;if(fs::is_regular_file(test,ec)){path=test;break;}
                    }
                }
                result=fromExe(path);
            }
        }catch(...){result=nullptr;}
        if(result)++loaded;
        images.emplace(key,result);return result;
    }
    FrameworkElement view(Bitmap const& bmp){
        if(bmp){
            Image img;img.Width(20);img.Height(20);img.VerticalAlignment(VerticalAlignment::Center);
            img.Source(bmp);return img;
        }
        FontIcon fallback;fallback.Glyph(L"\xECAA");fallback.Width(20);fallback.FontSize(16);fallback.VerticalAlignment(VerticalAlignment::Center);return fallback;
    }
    FrameworkElement manual(Rule const& rule){
        auto path=rule.path.empty()?rule.name:rule.path;
        return view(resolve(L"exe:"+path,nullptr,path));
    }
    Grid gameTitle(steam::Game const& g){
        Grid content;ColumnDefinition iconCol,caption;
        iconCol.Width(GridLengthHelper::Auto());content.ColumnDefinitions().Append(iconCol);
        content.ColumnDefinitions().Append(caption);content.ColumnSpacing(10);
        content.Children().Append(view(resolve(L"game:"+g.id,&g,{})));
        TextBlock text;text.Text(g.title);text.VerticalAlignment(VerticalAlignment::Center);
        text.TextTrimming(TextTrimming::CharacterEllipsis);Grid::SetColumn(text,1);
        content.Children().Append(text);return content;
    }
};
}
