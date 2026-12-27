# Builds the Skyrim 1.7 DLL of SkillRing (same sources, alandtse's CommonLibSSE-NG) in build17\,
# so the normal SE/AE build stays untouched. Pattern from BondedSteeds' tools/build17.ps1.
$ErrorActionPreference = 'Stop'
$proj = $PSScriptRoot
$lib = if ($env:COMMONLIB17_PATH) { $env:COMMONLIB17_PATH } else { 'C:/SkyrimMods/lib/commonlibsse-ng-alandtse' }
if (-not (Test-Path "$lib\xmake.lua")) { throw "CommonLibSSE-NG for 1.7 not found: $lib" }
$work = "$proj\build17"
New-Item -ItemType Directory -Force $work | Out-Null
Copy-Item "$proj\build17cfg\xmake.lua" "$work\xmake.lua" -Force
$env:PATH = "C:\SkyrimMods\tools\xmake;$env:PATH"
if (-not $env:CURL_CA_BUNDLE -and (Test-Path 'G:\HeartboundVoice\ca-bundle.pem')) { $env:CURL_CA_BUNDLE = 'G:\HeartboundVoice\ca-bundle.pem' }
$env:COMMONLIB_PATH = $lib
$env:SR_ROOT = $proj -replace '\\', '/'
$env:XSE_TES5_MODS_PATH = "$work\install"
Push-Location $work
try {
    xmake f -P . -p windows -a x64 -m release --skyrim_vr=n --skse_xbyak=y -y *> "$work\build.log"
    xmake -P . -y -j 12 *>> "$work\build.log"
    "EXIT $LASTEXITCODE" | Out-File -Append -Encoding utf8 "$work\build.log"
} finally { Pop-Location }
