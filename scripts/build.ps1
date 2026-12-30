param(
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]] $BloodArgs
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root

if (-not $BloodArgs -or $BloodArgs.Count -eq 0) {
    $BloodArgs = @("-o", "bloodycord.exe")
}

if ($env:BLOOD_CC) {
    $env:BLOOD_CC = $env:BLOOD_CC
} elseif (Get-Command clang.exe -ErrorAction SilentlyContinue) {
    $env:BLOOD_CC = (Get-Command clang.exe).Source
}

& blood build @BloodArgs
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
