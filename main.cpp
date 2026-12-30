#include "Tray.h"
#undef GetCurrentTime
#ifdef DUMBIME_SHARED
#include "Runtime.h"
#endif
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Automation.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Markup.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <microsoft.ui.xaml.window.h>

#include <commctrl.h>
#pragma comment(lib,"comctl32.lib")
using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;
#include "Icons.h"
#include "Update.h"
bool exiting=false, expanded=false, userSized=false;
inline void fitRows(bool initial=false){
    if(!initial && (IsZoomed(panel)||IsIconic(panel)))return;
    auto dpi=GetDpiForWindow(panel);
    RECT r{};GetWindowRect(panel,&r);
    int width=initial?MulDiv(584,dpi,96):r.right-r.left;
    int minimum=MulDiv((expanded?340:224)+(width<MulDiv(550,dpi,96)?90:0),dpi,96);
    if(!initial && userSized && r.bottom-r.top>=minimum)return;
    int height=userSized?minimum:MulDiv(238+(expanded?306:0)+58*int(std::min<size_t>(6,guard.targets.size())),dpi,96);
    height=std::max(height,minimum);
    MONITORINFO monitor{sizeof(monitor)};
    if(GetMonitorInfoW(MonitorFromWindow(panel,MONITOR_DEFAULTTONEAREST),&monitor))
        height=std::min(height,int(monitor.rcWork.bottom-monitor.rcWork.top));
    SetWindowPos(panel,nullptr,0,0,width,height,SWP_NOZORDER|SWP_NOMOVE|SWP_NOACTIVATE);
}
LRESULT CALLBACK panelProc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR){
    if(m==WM_CLOSE && !exiting && IsWindow(listener)){ShowWindow(h,SW_HIDE);return 0;}
    if(m==WM_SIZING){
        userSized=true;
        auto r=reinterpret_cast<RECT*>(l);
        auto dpi=GetDpiForWindow(h);
        if(r->right-r->left<MulDiv(550,dpi,96)){
            int needed=MulDiv(expanded?430:314,dpi,96);
            if(r->bottom-r->top<needed){
                if(w==WMSZ_TOP||w==WMSZ_TOPLEFT||w==WMSZ_TOPRIGHT)r->top=r->bottom-needed;
                else r->bottom=r->top+needed;
                return TRUE;
            }
        }
    }
    if(m==WM_WINDOWPOSCHANGING && !IsZoomed(h) && !IsIconic(h)){
        auto p=reinterpret_cast<WINDOWPOS*>(l);
        auto dpi=GetDpiForWindow(h);
        if(!(p->flags&SWP_NOSIZE) && p->cx>0 && p->cy>0 && p->cx<MulDiv(550,dpi,96))
            p->cy=std::max(p->cy,MulDiv(expanded?430:314,dpi,96));
    }
    if(m==WM_GETMINMAXINFO){
        auto mm=reinterpret_cast<MINMAXINFO*>(l);
        auto dpi=GetDpiForWindow(h);
        mm->ptMinTrackSize={MulDiv(360,dpi,96),MulDiv(expanded?340:224,dpi,96)};
        return 0;
    }
    return DefSubclassProc(h,m,w,l);
}
#include <winrt/Windows.UI.Xaml.Interop.h>
#include <winrt/Microsoft.UI.Xaml.XamlTypeInfo.h>
struct App : ApplicationT<App,Markup::IXamlMetadataProvider> {
    XamlTypeInfo::XamlControlsXamlMetaDataProvider meta;
    auto GetXamlType(Windows::UI::Xaml::Interop::TypeName const& t){return meta.GetXamlType(t);}
    auto GetXamlType(hstring const& t){return meta.GetXamlType(t);}
    auto GetXmlnsDefinitions(){return meta.GetXmlnsDefinitions();}
    Window window{nullptr};
    std::vector<FrameworkElement> libraryControls;
    void OnLaunched(LaunchActivatedEventArgs const&) {
        try {start();}catch(...){
            auto err=to_message();MessageBoxW(nullptr,err.c_str(),tr(L"init"),MB_ICONERROR);
            ExitProcess(5);
        }
    }
    void start(){
        Resources(XamlControlsResources());
        window=Window();window.Title(L"DumbIME");
        check_hresult(window.as<::IWindowNative>()->get_WindowHandle(&panel));
        SetWindowSubclass(panel,panelProc,1,0);
        buildUI(true);
    }
    void buildUI(bool first){
        hstring oldQuery;bool wasEditing=false;
        if(!first){
            auto old=window.Content().as<FrameworkElement>();
            oldQuery=old.FindName(L"Search").as<TextBox>().Text();
            wasEditing=old.FindName(L"Blacklist").as<Primitives::ToggleButton>().IsChecked().Value();
        }
        auto ui=Markup::XamlReader::Load(lang::markup(LR"X(
<Grid xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml" Background="{ThemeResource ApplicationPageBackgroundThemeBrush}" Padding="20,14,20,16">
 <Grid.RowDefinitions>
  <RowDefinition Height="Auto"/>
  <RowDefinition Height="*"/>
  <RowDefinition Height="Auto"/>
 </Grid.RowDefinitions>
 <StackPanel Spacing="10">
  <Grid x:Name="Header" ColumnSpacing="10" RowSpacing="4">
   <Grid.ColumnDefinitions><ColumnDefinition Width="Auto"/><ColumnDefinition Width="*"/><ColumnDefinition Width="Auto"/><ColumnDefinition Width="Auto"/></Grid.ColumnDefinitions>
   <FontIcon Glyph="&#xE765;" FontSize="22" VerticalAlignment="Center" Foreground="{ThemeResource AccentTextFillColorPrimaryBrush}"/>
   <TextBlock Grid.Column="1" TextTrimming="CharacterEllipsis" Text="@title@" VerticalAlignment="Center" FontSize="18" FontWeight="SemiBold"/>
   <ComboBox x:Name="Language" Grid.Column="2" Width="126" VerticalAlignment="Center" AutomationProperties.Name="@language@" ToolTipService.ToolTip="@language@"/>
   <ToggleSwitch Grid.Column="3" x:Name="Enabled" OnContent="" OffContent="" MinWidth="0" VerticalAlignment="Center" AutomationProperties.Name="@title@"/>
  </Grid>
  <StackPanel Spacing="6">
  <Grid x:Name="SteamRow" Padding="12,9" ColumnSpacing="10" CornerRadius="8" Background="{ThemeResource CardBackgroundFillColorDefaultBrush}" BorderBrush="{ThemeResource CardStrokeColorDefaultBrush}" BorderThickness="1">
   <Grid.ColumnDefinitions><ColumnDefinition Width="Auto"/><ColumnDefinition Width="*"/><ColumnDefinition Width="Auto"/><ColumnDefinition Width="Auto"/><ColumnDefinition Width="Auto"/></Grid.ColumnDefinitions>
   <ToggleSwitch x:Name="SteamSwitch" Width="42" MinWidth="0" OnContent="" OffContent="" VerticalAlignment="Center" AutomationProperties.Name="@steam@"/>
   <Button Grid.Column="1" x:Name="ExpandSteam" Background="Transparent" BorderThickness="0" Padding="10,0" Height="32" MinWidth="0" HorizontalAlignment="Left" HorizontalContentAlignment="Left" AutomationProperties.Name="@expand@">
    <StackPanel Orientation="Horizontal" VerticalAlignment="Center" Spacing="8">
     <TextBlock x:Name="SteamInfo" Text="Steam" FontWeight="SemiBold" VerticalAlignment="Center" FontSize="14"/>
     <FontIcon x:Name="Chevron" FontSize="11" Glyph="&#xE70D;" VerticalAlignment="Center"/>
    </StackPanel>
   </Button>
   <ComboBox Grid.Column="2" x:Name="SteamLayout" Width="150" VerticalAlignment="Center" AutomationProperties.Name="@layout@"/>
   <ToggleButton Grid.Column="3" x:Name="SteamLock" Width="34" Height="32" Padding="0" VerticalAlignment="Center" AutomationProperties.Name="@lock@"><FontIcon FontSize="15"/></ToggleButton>
   <ToggleButton Grid.Column="4" Width="78" x:Name="Blacklist" Content="@blacklist@" Padding="4,0" Height="32" VerticalAlignment="Center"/>
  </Grid>
  <StackPanel x:Name="LibraryPanel" Spacing="6" Padding="12,6,12,6" Visibility="Collapsed">
   <Grid ColumnSpacing="8">
    <Grid.ColumnDefinitions><ColumnDefinition Width="*"/><ColumnDefinition Width="Auto"/></Grid.ColumnDefinitions>
    <TextBox x:Name="Search" PlaceholderText="@search@"/>
    <Button Grid.Column="1" x:Name="Rescan" Width="36" Height="32" Padding="0" AutomationProperties.Name="@rescan@" ToolTipService.ToolTip="@rescan@"><FontIcon FontSize="15" Glyph="&#xE72C;"/></Button>
   </Grid>
  </StackPanel>
  </StackPanel>
 </StackPanel>
 <ScrollViewer Grid.Row="1" x:Name="ListViewport" HorizontalScrollMode="Disabled" HorizontalScrollBarVisibility="Disabled" HorizontalContentAlignment="Stretch" VerticalScrollBarVisibility="Auto">
  <StackPanel Spacing="6" HorizontalAlignment="Stretch">
   <StackPanel x:Name="Games" Spacing="2" Margin="12,0,12,0"/>
   <StackPanel x:Name="Rows" Spacing="6"/>
  </StackPanel>
 </ScrollViewer>
 <Button Grid.Row="2" x:Name="Add" Margin="0,10,0,0" HorizontalAlignment="Stretch" Height="34" HorizontalContentAlignment="Center" Content="@add@"/>
</Grid>)X")).as<FrameworkElement>();
        window.Content(ui);
        auto languages=ui.FindName(L"Language").as<ComboBox>();
        for(int i=0;i<5;++i)
            languages.Items().Append(box_value(hstring(i?lang::names[i]:tr(L"system"))));
        languages.SelectedIndex(lang::choice);
        languages.SelectionChanged([this](Windows::Foundation::IInspectable const& sender,auto&&){
            auto index=sender.as<ComboBox>().SelectedIndex();
            if(index<0||index>=5||index==lang::choice)return;
            window.DispatcherQueue().TryEnqueue([this,index]{
                if(!WritePrivateProfileStringW(L"UI",L"Language",lang::codes[index],configPath.c_str())){
                    MessageBoxW(panel,tr(L"saveError"),L"DumbIME",MB_OK);return;
                }
                lang::choice=index;
                guard.leave(GetForegroundWindow());
                guard.tick(GetForegroundWindow());
                buildUI(false);
            });
        });
        auto header=ui.FindName(L"Header").as<Grid>();
        auto steamRow=ui.FindName(L"SteamRow").as<Grid>();
        auto enabled=ui.FindName(L"Enabled").as<ToggleSwitch>();

        
        auto rows=ui.FindName(L"Rows").as<StackPanel>();
        auto adapt=[](Grid const& grid,bool heading,bool compact){
            auto children=grid.Children();

            auto rowDefs=grid.RowDefinitions();
            if((rowDefs.Size()>0)==compact)return;
            if(compact){
                RowDefinition top,bottom;top.Height(GridLengthHelper::Auto());bottom.Height(GridLengthHelper::Auto());
                rowDefs.Append(top);rowDefs.Append(bottom);grid.RowSpacing(6);
            }else{rowDefs.Clear();grid.RowSpacing(0);}
            for(uint32_t i=0;i<children.Size();i++){
                auto child=children.GetAt(i).as<FrameworkElement>();
                Grid::SetColumnSpan(child,1);Grid::SetColumn(child,i);Grid::SetRow(child,0);
            }
            if(heading){
                auto langBox=children.GetAt(2).as<ComboBox>();
                if(compact){
                    Grid::SetColumnSpan(children.GetAt(1).as<FrameworkElement>(),2);
                    Grid::SetRow(langBox,1);Grid::SetColumn(langBox,0);Grid::SetColumnSpan(langBox,4);
                }
                langBox.HorizontalAlignment(compact?HorizontalAlignment::Left:HorizontalAlignment::Stretch);
            }else{
                auto picker=children.GetAt(2).as<ComboBox>();
                if(compact){
                    Grid::SetColumnSpan(children.GetAt(1).as<FrameworkElement>(),4);
                    Grid::SetRow(picker,1);Grid::SetColumn(picker,0);Grid::SetColumnSpan(picker,3);
                    Grid::SetRow(children.GetAt(3).as<FrameworkElement>(),1);
                    Grid::SetRow(children.GetAt(4).as<FrameworkElement>(),1);
                }
                picker.Width(compact?std::numeric_limits<double>::quiet_NaN():150.0);
                picker.HorizontalAlignment(HorizontalAlignment::Stretch);
            }
        };
        ui.SizeChanged([header,steamRow,rows,adapt](auto&&,SizeChangedEventArgs const& e){
            bool narrow=e.NewSize().Width<532;
            adapt(header,true,narrow);adapt(steamRow,false,narrow);
            for(auto const& row:rows.Children())adapt(row.as<Grid>(),false,narrow);
        });
        refresh=[=]{
            enabled.IsOn(guard.enabled);
            
            auto tip=L"DumbIME\n"+guard.status;
            wcsncpy_s(icon.szTip,tip.c_str(),_TRUNCATE);
            if(listener) Shell_NotifyIconW(NIM_MODIFY,&icon);
        };
        refresh();
        auto bind=[](ComboBox combo,Primitives::ToggleButton fixed,Rule const& rule,wstring name){
                auto choices=available();
                int selected=-1;
                for(auto const& item:choices){
                    if(item.id==rule.layout)selected=(int)combo.Items().Size();
                    combo.Items().Append(box_value(hstring(item.label)));
                }
                if(selected<0) combo.PlaceholderText(rule.layout==defaultId?tr(L"missing"):tr(L"choose"));
                combo.SelectedIndex(selected);fixed.IsChecked(rule.fixed);
                combo.SelectionChanged([name,choices](Windows::Foundation::IInspectable const& sender,auto&&){
                    auto idx=sender.as<ComboBox>().SelectedIndex();
                    if(idx<0||size_t(idx)>=choices.size())return;
                    if(auto item=(name.empty()?&guard.automatic:guard.find(name));item&&item->layout!=choices[idx].id){
                        item->layout=choices[idx].id;resetGuard();
                    }
                });
                auto paint=[](Primitives::ToggleButton const& button){
                    bool locked=button.IsChecked().Value();
                    button.Content().as<FontIcon>().Glyph(locked?L"\xE72E":L"\xE785");
                    ToolTipService::SetToolTip(button,box_value(hstring(locked?tr(L"locked"):tr(L"once"))));
                };
                paint(fixed);
                auto changed=[name,paint](Windows::Foundation::IInspectable const& sender,auto&&){
                    auto button=sender.as<Primitives::ToggleButton>();paint(button);bool on=button.IsChecked().Value();
                    if(auto item=(name.empty()?&guard.automatic:guard.find(name));item&&item->fixed!=on){item->fixed=on;resetGuard();}
                };
                fixed.Checked(changed);fixed.Unchecked(changed);
        };
        auto steamLayout=ui.FindName(L"SteamLayout").as<ComboBox>();
        auto steamLock=ui.FindName(L"SteamLock").as<Primitives::ToggleButton>();
        bind(steamLayout,steamLock,guard.automatic,L"");
        auto art=std::make_shared<icons::Cache>();
        auto rebuild=[rows,bind,art,adapt,steamRow]{
            rows.Children().Clear();

            for(auto const& rule:guard.targets){auto name=rule.name;
                auto row=Markup::XamlReader::Load(lang::markup(LR"X(
<Grid xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" Padding="12,9" ColumnSpacing="10" VerticalAlignment="Center" CornerRadius="8" Background="{ThemeResource CardBackgroundFillColorDefaultBrush}" BorderBrush="{ThemeResource CardStrokeColorDefaultBrush}" BorderThickness="1">
<Grid.ColumnDefinitions><ColumnDefinition Width="Auto"/><ColumnDefinition Width="*"/><ColumnDefinition Width="Auto"/><ColumnDefinition Width="Auto"/><ColumnDefinition Width="Auto"/></Grid.ColumnDefinitions>
<FontIcon Glyph="&#xECAA;" FontSize="17" Width="20" VerticalAlignment="Center"/>
<TextBlock Grid.Column="1" VerticalAlignment="Center" TextLineBounds="Tight" MaxLines="1" TextTrimming="CharacterEllipsis"/>
<ComboBox Grid.Column="2" Width="150" VerticalAlignment="Center" AutomationProperties.Name="@target@"/>
<ToggleButton Grid.Column="3" Width="34" Height="32" Padding="0" VerticalAlignment="Center" AutomationProperties.Name="@lock@"><FontIcon FontSize="15"/></ToggleButton>
<Button Grid.Column="4" Height="32" Width="78" VerticalAlignment="Center" VerticalContentAlignment="Center" HorizontalContentAlignment="Center" Padding="3,0" AutomationProperties.Name="@remove@">
  <TextBlock Text="@remove@" TextLineBounds="Tight" VerticalAlignment="Center"/>
</Button>
</Grid>)X")).as<Grid>();
                row.Children().SetAt(0,art->manual(rule));
                auto title=row.Children().GetAt(1).as<TextBlock>();
                title.Text(name);ToolTipService::SetToolTip(title,box_value(hstring(name)));
                auto combo=row.Children().GetAt(2).as<ComboBox>();
                auto fixed=row.Children().GetAt(3).as<Primitives::ToggleButton>();
                bind(combo,fixed,rule,name);
                row.Children().GetAt(4).as<Button>().Click([name,weak=make_weak(row),parent=make_weak(rows)](auto&&,auto&&){
                    auto container=parent.get();auto item=weak.get();uint32_t idx{};
                    if(!container||!item||!container.Children().IndexOf(item,idx))return;
                    std::erase_if(guard.targets,[&](auto& r){return same(r.name,name);});container.Children().RemoveAt(idx);resetGuard();fitRows();

                });
                adapt(row,false,steamRow.RowDefinitions().Size()>0);
                rows.Children().Append(row);
            }
        };
        rebuild();
        ui.FindName(L"Add").as<Button>().Click([rebuild](auto&&,auto&&){
            auto file=pick();auto name=basenameOf(file);if(name.empty())return;
            if(guard.matches(name)||guard.targets.size()>=256){MessageBoxW(panel,tr(L"duplicate"),L"DumbIME",MB_OK);return;}
            guard.targets.emplace_back(name);guard.targets.back().path=file;rebuild();resetGuard();fitRows();
        });
        enabled.Toggled([](auto const& sender,auto&&){if(guard.enabled!=sender.template as<ToggleSwitch>().IsOn()){guard.enabled=sender.template as<ToggleSwitch>().IsOn();resetGuard();}});
        auto steamSwitch=ui.FindName(L"SteamSwitch").as<ToggleSwitch>();
        auto info=ui.FindName(L"SteamInfo").as<TextBlock>();
        auto black=ui.FindName(L"Blacklist").as<Primitives::ToggleButton>();
        auto viewport=ui.FindName(L"ListViewport").as<ScrollViewer>();
        auto panelList=ui.FindName(L"LibraryPanel").as<StackPanel>();
        auto expand=ui.FindName(L"ExpandSteam").as<Button>();
        auto arrow=ui.FindName(L"Chevron").as<FontIcon>();
        auto games=ui.FindName(L"Games").as<StackPanel>();
        auto search=ui.FindName(L"Search").as<TextBox>();
        auto rescan=ui.FindName(L"Rescan").as<Button>();
        libraryControls={viewport,panelList,expand,arrow,black,games,search,rescan};
        auto summary=[info,steamLayout,steamLock,btn=make_weak(black),exp=make_weak(expand)]{
            auto& lib=guard.library;
            auto b=btn.get();if(!b)return;
            b.IsEnabled(lib.enabled);steamLayout.IsEnabled(lib.enabled);steamLock.IsEnabled(lib.enabled);
            auto count=std::count_if(lib.games.begin(),lib.games.end(),[&](auto& g){return lib.blocked.contains(g.id);});
            info.Text(lib.enabled?hstring(L"Steam  "+std::to_wstring(lib.games.size())):hstring(L"Steam"));if(auto e=exp.get())e.IsEnabled(lib.enabled);
            ToolTipService::SetToolTip(info,box_value(hstring(lang::counts(L"stats",lib.folders,lib.games.size()))));
            ToolTipService::SetToolTip(b,box_value(hstring(lang::counts(L"blocked",count))));
        };
        auto render=[art,weak=make_weak(games),query=make_weak(search),edit=make_weak(black),summary]{
            auto host=weak.get();auto input=query.get();if(!host||!input)return;
            host.Children().Clear();auto editButton=edit.get();if(!expanded||!editButton)return;bool editing=editButton.IsChecked().Value();
            wstring q(input.Text());
            for(auto& g:guard.library.games){
                auto str=g.title+L" "+g.folder+L" "+g.id;
                if(!q.empty()&&FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,FIND_FROMSTART|NORM_IGNORECASE,str.c_str(),-1,q.c_str(),-1,nullptr,nullptr,nullptr,0)<0)continue;
                if(!editing){
                    Grid line;line.Height(34);
                    line.Padding(Thickness{6,0,14,0});
                    ColumnDefinition left,right;right.Width(GridLengthHelper::Auto());
                    line.ColumnDefinitions().Append(left);line.ColumnDefinitions().Append(right);
                    auto title=art->gameTitle(g);
                    line.Children().Append(title);
                    ToolTipService::SetToolTip(title,box_value(hstring(g.folder)));
                    Primitives::ToggleButton exclude;
                    exclude.Width(32);exclude.Height(30);exclude.Padding(Thickness{0,0,0,0});
                    FontIcon glyph;glyph.Glyph(L"\xE733");glyph.FontSize(15);
                    exclude.Content(glyph);Grid::SetColumn(exclude,1);
                    exclude.IsChecked(guard.library.blocked.contains(g.id));
                    auto paint=[title,name=g.title](Primitives::ToggleButton const& button){
                        bool blocked=button.IsChecked().Value();
                        title.Opacity(blocked?0.52:1.0);
                        wstring action=blocked?tr(L"include"):tr(L"exclude");
                        ToolTipService::SetToolTip(button,box_value(hstring(action)));
                        Automation::AutomationProperties::SetName(button,name+L", "+action);
                    };
                    paint(exclude);
                    auto change=[id=g.id,paint,summary](Windows::Foundation::IInspectable const& sender,auto&&){
                        auto button=sender.as<Primitives::ToggleButton>();
                        if(button.IsChecked().Value())guard.library.blocked.insert(id);
                        else guard.library.blocked.erase(id);
                        paint(button);summary();resetGuard();
                    };
                    exclude.Checked(change);exclude.Unchecked(change);
                    line.Children().Append(exclude);
                    host.Children().Append(line);continue;
                }
                CheckBox cb;auto text=art->gameTitle(g);
                cb.Content(text);cb.HorizontalAlignment(HorizontalAlignment::Stretch);
                ToolTipService::SetToolTip(cb,box_value(hstring(g.folder)));
                cb.IsChecked(guard.library.blocked.contains(g.id));
                auto toggle=[id=g.id,summary](Windows::Foundation::IInspectable const& sender,auto&&){
                    if(sender.as<CheckBox>().IsChecked().Value())guard.library.blocked.insert(id);
                    else guard.library.blocked.erase(id);
                    summary();resetGuard();
                };
                cb.Checked(toggle);cb.Unchecked(toggle);host.Children().Append(cb);
            }
            if(host.Children().Size()==0){TextBlock t;t.Text(tr(L"none"));host.Children().Append(t);}
        };
        auto showList=[scroll=make_weak(viewport),weak=make_weak(panelList),chevron=make_weak(arrow),q=make_weak(search),edit=make_weak(black),render](bool show){
            auto host=weak.get();auto glyph=chevron.get();auto box=q.get();auto mode=edit.get();
            if(!host||!glyph||!box||!mode)return;
            bool resize=expanded!=show;expanded=show;
            if(!show)mode.IsChecked(false);
            glyph.Glyph(show?L"\xE70E":L"\xE70D");
            host.Visibility(show?Visibility::Visible:Visibility::Collapsed);
            box.PlaceholderText(mode.IsChecked().Value()?tr(L"check"):tr(L"search"));
            box.Text(L"");render();if(auto v=scroll.get())v.ChangeView(nullptr,box_value(0.0).as<Windows::Foundation::IReference<double>>(),nullptr,true);if(resize)fitRows();
        };
        expand.Click([showList](auto&&,auto&&){showList(!expanded);});
        black.Click([showList](auto&&,auto&&){showList(true);});
        steamSwitch.IsOn(guard.library.enabled);summary();render();
        steamSwitch.Toggled([summary,render,showList](Windows::Foundation::IInspectable const& sender,auto&&){
            guard.library.enabled=sender.as<ToggleSwitch>().IsOn();
            if(guard.library.enabled)guard.library.scan();else showList(false);
            summary();render();resetGuard();
        });
        search.TextChanged([render](auto&&,auto&&){render();});
        rescan.Click([render,summary,art](auto&&,auto&&){art->images.clear();guard.library.scan();summary();render();resetGuard();});
#ifndef TEST_STEAM_VIEW
        if(first)setupTray();
#endif
        if(!first){
            if(expanded){
                black.IsChecked(wasEditing);showList(true);search.Text(oldQuery);render();
            }
            return;
        }
        auto dpi=GetDpiForWindow(panel);
        fitRows(true);
        SendMessageW(panel,WM_SETICON,ICON_SMALL,(LPARAM)icon.hIcon);
        SendMessageW(panel,WM_SETICON,ICON_BIG,(LPARAM)LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCE(101)));
#ifndef TEST_STEAM_VIEW
        window.Activated([this](auto&&,WindowActivatedEventArgs const& args){
            if(args.WindowActivationState()!=WindowActivationState::Deactivated)
                window.DispatcherQueue().TryEnqueue([this]{updates::check(window);});
        });
#endif
        window.Activate();
#ifdef TEST_STEAM_VIEW
        auto validate=[=]{
            std::ofstream trace("view-test.log");
            for(int i=1;i<=4;++i){
                auto prior=lang::choice;lang::choice=i;
                auto translated=Markup::XamlReader::Load(lang::markup(LR"X(<Button xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" Content="@add@"/>)X")).as<Button>();
                trace<<"locale "<<to_string(hstring(lang::codes[i]))<<" "<<to_string(unbox_value<hstring>(translated.Content()))<<std::endl;
                lang::choice=prior;
            }
            trace<<"init "<<expanded<<" "<<games.Children().Size()<<std::endl;
            showList(true);
            trace<<"open "<<expanded<<" "<<games.Children().Size()<<" visible "<<(panelList.Visibility()==Visibility::Visible)<<std::endl;
            trace<<"decoded "<<art->loaded<<" of "<<art->images.size()<<std::endl;
            Rule testApp{L"DumbIME.exe"};testApp.path=(fs::current_path().parent_path()/L"release/DumbIME.exe").wstring();
            trace<<"manual icon "<<bool(art->manual(testApp).try_as<Image>())<<std::endl;
            search.Text(L"Fallout");render();
            trace<<"search "<<games.Children().Size()<<std::endl;
            configPath=fs::current_path()/L"inline-test.ini";
            guard.enabled=false;
            auto inlineButton=games.Children().GetAt(0).as<Grid>().Children().GetAt(1).as<Primitives::ToggleButton>();
            inlineButton.IsChecked(false);inlineButton.IsChecked(true);
            auto persisted=[]{
                wchar_t ids[32768]{};
                GetPrivateProfileStringW(L"Steam",L"Excluded",L"",ids,32768,configPath.c_str());
                return (wstring(L" ")+ids+L" ").find(L" 1151340 ")!=wstring::npos;
            };
            bool added=guard.library.blocked.contains(L"1151340")&&persisted();
            render();
            auto again=games.Children().GetAt(0).as<Grid>().Children().GetAt(1).as<Primitives::ToggleButton>();
            bool retained=again.IsChecked().Value();
            again.IsChecked(false);
            bool removed=!guard.library.blocked.contains(L"1151340")&&!persisted();
            trace<<"inline added "<<added<<" retained "<<retained<<" removed "<<removed<<std::endl;
            black.IsChecked(true);showList(true);
            trace<<"checklist "<<games.Children().Size()<<" firstCheck "<<bool(games.Children().GetAt(0).try_as<CheckBox>())<<std::endl;
            showList(false);
            trace<<"closed "<<(!expanded)<<" "<<games.Children().Size()<<" hidden "<<(panelList.Visibility()==Visibility::Collapsed)<<std::endl;
        };
        validate();
        showList(true);
        DispatcherTimer timer;
        timer.Interval(std::chrono::milliseconds(350));
        timer.Tick([=,this,keep=timer,step=0](auto&&,auto&&) mutable {
            (void)keep;
            auto page=window.Content().as<FrameworkElement>();
            auto steam=page.FindName(L"SteamRow").as<Grid>();
            auto top=page.FindName(L"Header").as<Grid>();
            std::ofstream metrics("bounds.log",std::ios::app);
            metrics<<"step "<<step<<" width "<<page.ActualWidth()<<" height "<<page.ActualHeight()<<" rows "<<steam.RowDefinitions().Size()<<std::endl;
            for(auto group:{top,steam}){
                for(auto const& node:group.Children()){
                    auto child=node.as<FrameworkElement>();
                    auto pos=child.TransformToVisual(group).TransformPoint({0,0});
                    metrics<<pos.X<<"+"<<child.ActualWidth()<<" ";
                    if(pos.X< -1||pos.X+child.ActualWidth()>group.ActualWidth()+1||child.ActualWidth()<1){metrics<<"overflow"<<std::endl;ExitProcess(12);}
                }
                metrics<<std::endl;
            }
            if(step>=3){
                auto currentUI=window.Content().as<FrameworkElement>();
                auto picker=currentUI.FindName(L"Language").as<ComboBox>();
                auto input=currentUI.FindName(L"Search").as<TextBox>();
                auto mode=currentUI.FindName(L"Blacklist").as<Primitives::ToggleButton>();
                auto list=currentUI.FindName(L"Games").as<StackPanel>();
                std::ofstream log("view-test.log",std::ios::app);
                if(step>3){
                    int expected=(step-4)%5;
                    wchar_t code[32]{};
                    GetPrivateProfileStringW(L"UI",L"Language",L"",code,32,configPath.c_str());
                    bool ok=picker.SelectedIndex()==expected && lang::choice==expected && wstring(code)==lang::codes[expected]
                         && unbox_value<hstring>(currentUI.FindName(L"Add").as<Button>().Content())==tr(L"add")
                         && expanded && input.Text()==L"Fallout" && mode.IsChecked().Value() && list.Children().Size()>0;
                    log<<"language "<<expected<<" active "<<lang::choice<<" saved "<<to_string(hstring(code))<<" preserved "<<ok<<std::endl;
                    if(!ok)ExitProcess(9);
                }else{
                    mode.IsChecked(true);input.Text(L"Fallout");
                }
                if(step==8)ExitProcess(0);
                picker.SelectedIndex((step-3)%5);++step;return;
            }
            auto row=ui.FindName(L"SteamRow").as<Grid>();
            auto pos=row.TransformToVisual(ui).TransformPoint({0,0});
            std::ofstream trace("view-test.log",std::ios::app);
            trace<<"client "<<ui.ActualWidth()<<" x "<<ui.ActualHeight()<<" margins "<<pos.X<<" / "<<ui.ActualWidth()-row.ActualWidth()-pos.X<<" list "<<viewport.ActualHeight()<<" extent "<<viewport.ExtentHeight()<<std::endl;
            if(++step==3){languages.SelectedIndex(4);return;}
            userSized=true;
            SetWindowPos(panel,nullptr,0,0,MulDiv(step==1?1080:360,dpi,96),MulDiv(step==1?660:340,dpi,96),SWP_NOZORDER|SWP_NOMOVE|SWP_NOACTIVATE);
        });
        timer.Start();
#endif
    }
};
int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int){
#ifdef TEST_STEAM_VIEW
    HANDLE mutex=CreateMutexW(nullptr,FALSE,L"Local\\DumbIME.ExpandTest.v1");
#else
    HANDLE mutex=CreateMutexW(nullptr,FALSE,L"Local\\DumbIME.Single.v1");
#endif
    if(GetLastError()==ERROR_ALREADY_EXISTS){
        if(HWND h=FindWindowW(L"DumbIME.Tray.v1",nullptr))PostMessageW(h,showMsg,0,0);
        return 0;
    }
    try {
        initConfig();
#ifdef TEST_STEAM_VIEW
        guard.library.enabled=true;
        guard.library.games={{L"1151340",L"Fallout 76",L""}};
        for(int i=1;i<40;++i)
            guard.library.games.push_back({std::to_wstring(i),L"Test game "+std::to_wstring(i),L""});
#endif
#ifdef DUMBIME_SHARED
        Runtime runtime;
        if(FAILED(runtime.start())){
            MessageBoxW(nullptr,tr(L"install"),L"DumbIME",MB_ICONERROR);
            return 2;
        }
#endif

        init_apartment(apartment_type::single_threaded);
        
        Application::Start([](auto&&){make<App>();});
        refresh={};
    }catch(...){MessageBoxW(nullptr,to_message().c_str(),tr(L"start"),MB_ICONERROR);return 1;}
    CloseHandle(mutex);return 0;
}
