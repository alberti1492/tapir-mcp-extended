[CmdletBinding()]
param([string]$DevKitSupport = '')
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$AddOn = Join-Path $Root 'archicad-addon'
$Build = Join-Path $Root 'build/windows-ac29'
if (-not $DevKitSupport) {
    $DevKit = Join-Path $Root 'build/devkits/AC29'
    & python (Join-Path $AddOn 'Tools/download_and_unzip.py') 'https://github.com/GRAPHISOFT/archicad-api-devkit/releases/download/29.3000/API.Development.Kit.WIN.29.3000.zip' $DevKit
    if ($LASTEXITCODE -ne 0) { throw 'DevKit download failed.' }
    $DevKitSupport = Join-Path $DevKit 'Support'
}
if (-not (Test-Path (Join-Path $DevKitSupport 'Inc/ACAPinc.h'))) { throw 'Invalid AC29 DevKit.' }
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) { throw 'Run from VS2022 x64 Developer PowerShell (v143).' }
& cmake -S $AddOn -B $Build -G 'Visual Studio 17 2022' -A x64 -T v143 '-DAC_VERSION=29' "-DAC_API_DEVKIT_DIR=$DevKitSupport"
if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }
& cmake --build $Build --config RelWithDebInfo --parallel 4
if ($LASTEXITCODE -ne 0) { throw 'Native compilation failed.' }
$Binary = Join-Path $Build 'RelWithDebInfo/TapirAddOn_AC29_Win.apx'
if (-not (Test-Path $Binary)) { throw 'No Windows add-on produced.' }
New-Item (Join-Path $Root 'addon') -ItemType Directory -Force | Out-Null
Copy-Item $Binary (Join-Path $Root 'addon/TapirAddOn_AC29_Win.apx') -Force
Get-FileHash $Binary -Algorithm SHA256
