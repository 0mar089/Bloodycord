$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root

& blood --version
& blood check
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& blood test --show-output
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
