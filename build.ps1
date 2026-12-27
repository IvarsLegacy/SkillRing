param([string]$rt = 'ae')
Set-Location $PSScriptRoot
$env:PATH = "C:\SkyrimMods\tools\xmake;" + $env:PATH
$se = if ($rt -eq 'se') { 'y' } else { 'n' }
$ae = if ($rt -eq 'ae') { 'y' } else { 'n' }
if ($rt -eq 'both') { $se = 'y'; $ae = 'y' }
xmake f -P . -y -p windows -a x64 -m release --skyrim_ae=$ae --skyrim_se=$se --skse_xbyak=y *> "build-$rt.log"
xmake build -P . -y -j 12 SkillRing *>> "build-$rt.log"
"EXIT $LASTEXITCODE" | Out-File -Append -Encoding utf8 "build-$rt.log"
