# Builds the installer from what package.ps1 put together, for 32 and 64-bit Windows.
param(
    [Parameter(Mandatory)] [string] $Package64,
    [Parameter(Mandatory)] [string] $Package32,
    [Parameter(Mandatory)] [string] $Out,
    [string] $Iscc      # the Inno Setup compiler, if it isn't in its usual place
)
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot

if (-not $Iscc) {
    $Iscc = @(${env:ProgramFiles(x86)}, "$env:LOCALAPPDATA\Programs") |
        ForEach-Object { "$_\Inno Setup 6\ISCC.exe" } | Where-Object { Test-Path $_ } | Select-Object -First 1
    if (-not $Iscc) {
        throw "Inno Setup 6 isn't installed"
    }
}

$null = New-Item -ItemType Directory -Force $Out
& $Iscc /Qp "/DPackage64=$((Resolve-Path $Package64).Path)" "/DPackage32=$((Resolve-Path $Package32).Path)" `
    "/O$((Resolve-Path $Out).Path)" "$root\installer\subspace.iss"
if ($LASTEXITCODE) {
    throw "Inno Setup failed with exit code $LASTEXITCODE"
}
