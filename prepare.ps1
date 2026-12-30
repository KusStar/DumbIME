$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Path deps -Force | Out-Null
function Get-PinnedPackage($id,$version,$name,$hash){
    $file="deps\$name.zip"
    if(!(Test-Path $file)){
        curl.exe -fsSL --retry 2 "https://api.nuget.org/v3-flatcontainer/$id/$version/$id.$version.nupkg" -o $file
        if($LASTEXITCODE){throw "Download failed: $id"}
    }
    if((Get-FileHash $file).Hash -ne $hash){throw "Bad SHA256: $id"}
}
Get-PinnedPackage microsoft.windowsappsdk 1.6.250205002 sdk 2DD7A4B34D85393858B322152022CADF34DC6E587DC950363A878E57D01D6D6B
Get-PinnedPackage microsoft.web.webview2 1.0.2651.64 web C7909CDAB68A56D1B8EEB1D5B18B0E00122ED812A075A8BE785ED48DE689EECA
tar -xf deps\sdk.zip -C deps lib/uap10.0 lib/uap10.0.18362 include manifests tools/MSIX/win10-x64/Microsoft.WindowsAppRuntime.1.6.msix
if($LASTEXITCODE){throw 'SDK extraction failed'}
tar -xf deps\web.zip -C deps lib/Microsoft.Web.WebView2.Core.winmd
if($LASTEXITCODE){throw 'Metadata extraction failed'}
