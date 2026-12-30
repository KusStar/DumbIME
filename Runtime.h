#pragma once
#include <windows.h>
#include <appmodel.h>
// Use the system's Windows App Runtime, with a dependency scoped to this process.
struct Runtime {
    PACKAGEDEPENDENCY_CONTEXT ctx{};
    HRESULT start() {
        HRESULT hr=E_FAIL;
        auto api=LoadLibraryExW(L"api-ms-win-appmodel-runtime-l1-1-6.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!api) return HRESULT_FROM_WIN32(GetLastError());
        auto create=reinterpret_cast<decltype(&TryCreatePackageDependency)>(GetProcAddress(api,"TryCreatePackageDependency"));
        auto add=reinterpret_cast<decltype(&AddPackageDependency)>(GetProcAddress(api,"AddPackageDependency"));
        if(!create||!add)return E_NOTIMPL;
        for(auto family:{L"Microsoft.WindowsAppRuntime.1.8_8wekyb3d8bbwe",
                         L"Microsoft.WindowsAppRuntime.1.7_8wekyb3d8bbwe",
                         L"Microsoft.WindowsAppRuntime.1.6_8wekyb3d8bbwe"}) {
            PWSTR id=nullptr;
            hr=create(nullptr,family,{},PackageDependencyProcessorArchitectures_X64,
                PackageDependencyLifetimeKind_Process,nullptr,CreatePackageDependencyOptions_None,&id);
            if(SUCCEEDED(hr)){
                hr=add(id,0,AddPackageDependencyOptions_None,&ctx,nullptr);
                HeapFree(GetProcessHeap(),0,id);
            }
#ifdef PROBE
            wprintf(L"%s: %08x\n",family,(unsigned)hr);
#endif
            if(SUCCEEDED(hr))break;
        }
        return hr;
    }
};

