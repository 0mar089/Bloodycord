param(
    [string] $Output = "bloodycord.exe"
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root

if ($env:BLOOD_CC) {
    $env:BLOOD_CC = $env:BLOOD_CC
} elseif (Get-Command clang.exe -ErrorAction SilentlyContinue) {
    $env:BLOOD_CC = (Get-Command clang.exe).Source
}

if (-not (Test-Path native-deps\lib)) {
    & "$PSScriptRoot\native-deps.ps1"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

& blood build -o $Output
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
$Folder = Split-Path -Parent ([System.IO.Path]::GetFullPath($Output))
Copy-Item -Force native-deps\bin\libdave.dll $Folder
