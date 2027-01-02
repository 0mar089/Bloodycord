$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root

if (-not (Test-Path native-deps\lib)) {
    & "$PSScriptRoot\native-deps.ps1"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
& blood --version
& blood check
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& blood test --show-output
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
