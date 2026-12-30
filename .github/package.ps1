# Puts together what is in a release: the programs, the data and the licenses of everything in them.
param(
    [Parameter(Mandatory)] [string] $Main,      # directory with subspace.exe
    [Parameter(Mandatory)] [string] $Game,      # directory with subspacegame.exe
    [Parameter(Mandatory)] [string] $Data,      # directory with subspace.dat
    [Parameter(Mandatory)] [string] $Out
)
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot

$null = New-Item -ItemType Directory -Force "$Out/licenses"
Copy-Item "$Main/subspace.exe", "$Game/subspacegame.exe", "$Data/subspace.dat" $Out
Copy-Item "$root/COPYING" "$Out/COPYING.txt"

$licenses = [ordered]@{
    "cx"       = "lib/cx/LICENSE"
    "cxml"     = "lib/cxml/LICENSE.txt"
    "libexif"  = "lib/libexif/COPYING"
    "libjpeg"  = "lib/libjpeg/README"
    "libpng"   = "lib/libpng/LICENSE"
    "mbedtls"  = "lib/cx/3rdparty/mbedtls/LICENSE"
    "mimalloc" = "lib/cx/3rdparty/mimalloc/LICENSE"
    "nanosvg"  = "lib/nanosvg/LICENSE.txt"
    "sqlite"   = "lib/sqlite/LICENSE.md"
    "zlib"     = "lib/zlib/LICENSE"
    "screenshot-sound" = "docs/licenses/screenshot-sound.txt"
}
foreach ($name in $licenses.Keys) {
    Copy-Item "$root/$($licenses[$name])" "$Out/licenses/$name.txt"
}

# These only have a comment in a source file
$sources = [ordered]@{
    "disasm"   = "lib/disasm/x86/disasm.c"
    "digest"   = "lib/cx/cx/digest/md5.c"
    "pcg"      = "lib/cx/cx/math/pcg.c"
    "cstrutil" = "lib/cx/cx/xalloc/cstrutil.c"
}
$comment = '(?m)/\*(?:(?!\*/)[\s\S])*?Copyright[\s\S]*?\*/|(?:^//.*\r?\n)*//.*Copyright.*\r?\n(?:^//.*\r?\n)*'
foreach ($name in $sources.Keys) {
    $notice = [regex]::Match((Get-Content -Raw "$root/$($sources[$name])"), $comment).Value
    if (-not $notice) {
        throw "No copyright notice in $($sources[$name])"
    }
    Set-Content "$Out/licenses/$name.txt" $notice
}

# The one for pcg points to the Apache license, which Mbed TLS has the text of
$apache = [regex]::Match((Get-Content -Raw "$root/lib/cx/3rdparty/mbedtls/LICENSE"),
                         '[ \t]*Apache License\s+Version 2\.0[\s\S]*?END OF TERMS AND CONDITIONS').Value
if (-not $apache) {
    throw "No Apache license in that of Mbed TLS"
}
Add-Content "$Out/licenses/pcg.txt" "`n$apache"
