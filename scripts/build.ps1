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

& blood build -o $Output
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
