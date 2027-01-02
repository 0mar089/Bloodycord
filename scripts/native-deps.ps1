# Windows: puts the libraries that Bloodycord links in native-deps, and libdave.dll, which calls open, beside them.
# Needs Visual Studio's C++ build tools and vcpkg, in VCPKG_ROOT, VCPKG_INSTALLATION_ROOT or the PATH.
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root
$Triplet = "x64-windows-static-md"

$Vcpkg = $null
foreach ($Place in @($env:VCPKG_ROOT, $env:VCPKG_INSTALLATION_ROOT)) {
    if (-not $Vcpkg -and $Place -and (Test-Path "$Place\vcpkg.exe")) { $Vcpkg = "$Place\vcpkg.exe" }
}
if (-not $Vcpkg) {
    $Found = Get-Command vcpkg.exe -ErrorAction SilentlyContinue
    if (-not $Found) { throw "vcpkg was not found. Install it from https://vcpkg.io and set VCPKG_ROOT." }
    $Vcpkg = $Found.Source
}

$Installed = Join-Path $Root "native-deps\vcpkg"
& $Vcpkg install opus libsodium speexdsp libpng libjpeg-turbo libwebp "--triplet=$Triplet" "--x-install-root=$Installed" --classic
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
New-Item -ItemType Directory -Force native-deps\include, native-deps\lib, native-deps\bin, native-deps\licenses | Out-Null
Copy-Item -Recurse -Force "$Installed\$Triplet\include\*" native-deps\include
# The names that package.blood has, which are the ones of the other systems.
$Names = @{
    "opus.lib" = "opus"; "libsodium.lib" = "sodium"; "speexdsp.lib" = "speexdsp"; "libspeexdsp.lib" = "speexdsp"
    "libpng16.lib" = "png"; "jpeg.lib" = "jpeg"; "libwebp.lib" = "webp"; "webp.lib" = "webp"
    "libsharpyuv.lib" = "sharpyuv"; "sharpyuv.lib" = "sharpyuv"; "zlib.lib" = "z"; "zs.lib" = "z"; "z.lib" = "z"; "libzs.lib" = "z"; "libz.lib" = "z"
}
Get-ChildItem "$Installed\$Triplet\lib\*.lib" | ForEach-Object {
    if ($Names.ContainsKey($_.Name)) { Copy-Item -Force $_.FullName "native-deps\lib\$($Names[$_.Name]).lib" }
}
foreach ($Name in ($Names.Values | Sort-Object -Unique)) {
    if (-not (Test-Path "native-deps\lib\$Name.lib")) {
        Get-ChildItem "$Installed\$Triplet\lib" | ForEach-Object { Write-Host $_.Name }
        throw "$Name.lib is missing."
    }
}

# Discord's own build, from the same release as scripts/build-libdave.sh, checked against a fixed hash.
$Zip = Join-Path $Root "native-deps\libdave.zip"
Invoke-WebRequest -UseBasicParsing -OutFile $Zip -Uri "https://github.com/discord/libdave/releases/download/v1.3.0%2Fcpp/libdave-Windows-X64-boringssl.zip"
if ((Get-FileHash -Algorithm SHA256 $Zip).Hash -ne "82993C4A9E5836F1DCA01B4F7AFEBA72454321034DC41FDA74BC239F620BE6A2") { throw "libdave is not the expected file." }
Expand-Archive -Force $Zip native-deps\libdave
Copy-Item -Force native-deps\libdave\bin\libdave.dll native-deps\bin
Copy-Item -Force native-deps\libdave\licenses\* native-deps\licenses
Write-Host "native-deps is ready. scripts\build.ps1 puts libdave.dll beside the program."
