<#
.SYNOPSIS
Tells copies of Subspace that there is a new version, by signing the file they look at.

.DESCRIPTION
Create key:

    tools/signupdate.ps1 -NewKey D:\keys\subspace-update.pem

Sign update file:

    tools/signupdate.ps1 -Key D:\keys\subspace-update.pem -Version 1.1 -Setup Subspace-Setup.exe -AppImage Subspace-x86_64.AppImage

Writes site/update.txt. Needs PowerShell 7.
#>
#Requires -Version 7.0
[CmdletBinding(DefaultParameterSetName = "Sign")]
param(
    [Parameter(Mandatory, ParameterSetName = "NewKey")] [string] $NewKey,

    [Parameter(Mandatory, ParameterSetName = "Sign")] [string] $Key,
    [Parameter(Mandatory, ParameterSetName = "Sign")] [string] $Version,    # as in shared/version.h, such as 1.2-beta
    [Parameter(Mandatory, ParameterSetName = "Sign")] [string] $Setup,
    [Parameter(ParameterSetName = "Sign")] [string] $AppImage,              # left out if there is none for Linux
    [Parameter(ParameterSetName = "Sign")] [string] $Tag = "v$Version",
    [Parameter(ParameterSetName = "Sign")] [string] $Releases = "https://github.com/KesslerCascade/Subspace/releases",
    [Parameter(ParameterSetName = "Sign")] [string] $Out,
    # For a key that isn't in updatekey.h
    [Parameter(ParameterSetName = "Sign")] [switch] $Test,

    [securestring] $Passphrase      # asked for if not given
)
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot

function Get-PublicKey([System.Security.Cryptography.ECDsa] $Ecdsa) {
    $q = $Ecdsa.ExportParameters($false).Q
    [Convert]::ToBase64String([byte[]] (@(4) + $q.X + $q.Y))
}

function Get-Passphrase([string] $Prompt) {
    $secure = if ($Passphrase) { $Passphrase } else { Read-Host $Prompt -AsSecureString }
    ConvertFrom-SecureString $secure -AsPlainText
}

if ($NewKey) {
    if (Test-Path $NewKey) {
        throw "$NewKey is there already"
    }
    $pass = Get-Passphrase "Passphrase for the new key"
    if ($pass.Length -lt 8) {
        throw "The passphrase is too short"
    }
    if ($pass -cne (Get-Passphrase "Again")) {
        throw "They are not the same"
    }
    $ecdsa = [System.Security.Cryptography.ECDsa]::Create([System.Security.Cryptography.ECCurve+NamedCurves]::nistP256)
    $pbe = [System.Security.Cryptography.PbeParameters]::new("Aes256Cbc", "SHA256", 600000)
    Set-Content $NewKey $ecdsa.ExportEncryptedPkcs8PrivateKeyPem($pass, $pbe)
    Write-Host "Wrote $NewKey. Keep a copy in another place. This goes in subspace/update/updatekey.h:"
    Write-Output (Get-PublicKey $ecdsa)
    return
}

if ($Version -notmatch '^(\d+)\.(\d+)(?:\.(\d+))?(-[a-z0-9]+)?$') {
    throw "$Version is not a version, such as 1.1, 1.1.2 or 1.2-beta"
}
$numbers = "{0}.{1}.{2}" -f [int] $Matches[1], [int] $Matches[2], [int] $Matches[3]
$info = (Get-Item $Setup).VersionInfo
$has = "{0}.{1}.{2}" -f $info.FileMajorPart, $info.FileMinorPart, $info.FileBuildPart
if ($has -ne $numbers) {
    throw "$Setup is version $has, not $numbers"
}

$ecdsa = [System.Security.Cryptography.ECDsa]::Create()
$ecdsa.ImportFromEncryptedPem((Get-Content -Raw $Key), (Get-Passphrase "Passphrase for $Key"))
$public = Get-PublicKey $ecdsa
if (-not $Test -and -not (Get-Content -Raw "$root/subspace/update/updatekey.h").Contains("""$public""")) {
    throw "The public key of $Key is not in subspace/update/updatekey.h"
}

# What people will get has to be what was tested
function Get-File([string] $Path, [string] $Name) {
    $url = "$Releases/download/$Tag/$Name"
    $hash = (Get-FileHash $Path -Algorithm SHA256).Hash
    $served = New-TemporaryFile
    try {
        Invoke-WebRequest $url -OutFile $served
        if ((Get-FileHash $served -Algorithm SHA256).Hash -ne $hash) {
            throw "$url is another file than $Path"
        }
    } finally {
        Remove-Item $served
    }
    [ordered]@{ url = $url; size = (Get-Item $Path).Length; sha256 = $hash.ToLower() }
}

# The setup program has both versions
$file = Get-File $Setup "Subspace-Setup.exe"
$files = [ordered]@{ win64 = $file; win32 = $file }
if ($AppImage) {
    $files.linux64 = Get-File $AppImage "Subspace-x86_64.AppImage"
}

# On a single line, so that nothing on its way to the website can change the line endings in it
$json = [ordered]@{
    product = "Subspace"
    version = $Version
    page    = "$Releases/tag/$Tag"
    files   = $files
} | ConvertTo-Json -Compress -Depth 4
$sig = $ecdsa.SignData([Text.Encoding]::UTF8.GetBytes($json), "SHA256")    # r and s, 64 bytes

if (-not $Out) {
    $Out = "$root/site/update.txt"
}
$Out = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Out)
[IO.File]::WriteAllText($Out, [Convert]::ToBase64String($sig) + "`n" + $json)
Write-Host "Wrote $Out for version $Version"
