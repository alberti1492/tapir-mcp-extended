[CmdletBinding()]
param(
    [ValidateSet(29,30)][int]$ArchicadVersion = 29,
    [string]$DevKitSupport = '',
    [ValidateSet('Release','RelWithDebInfo')][string]$Configuration = 'RelWithDebInfo'
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$AddOn = Join-Path $Root 'archicad-addon'
$Build = Join-Path $Root "build\windows-ac$ArchicadVersion"
if (-not $DevKitSupport) {
    $DevKit = Join-Path $Root "build\devkits\AC$ArchicadVersion"
    $Url = "https://github.com/GRAPHISOFT/archicad-api-devkit/releases/download/$ArchicadVersion.3000/API.Development.Kit.WIN.$ArchicadVersion.3000.zip"
    & python (Join-Path $AddOn 'Tools\download_and_unzip.py') $Url $DevKit
    if ($LASTEXITCODE -ne 0) { throw 'DevKit download failed.' }
    $DevKitSupport = Join-Path $DevKit 'Support'
}
if (-not (Test-Path (Join-Path $DevKitSupport 'Inc\APIEnvir.h')) ) { throw "Invalid DevKit Support directory: $DevKitSupport" }
# Resource compilation also invokes cl.exe and rc.exe. Run from a VS 2022 x64 Developer shell.
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) { throw 'Use an x64 Native Tools Command Prompt/Developer PowerShell for Visual Studio 2022 (v143).' }
& cmake -S $AddOn -B $Build -G 'Visual Studio 17 2022' -A x64 -T v143 "-DAC_VERSION=$ArchicadVersion" "-DAC_API_DEVKIT_DIR=$DevKitSupport"
if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }
& cmake --build $Build --config $Configuration --parallel 2
if ($LASTEXITCODE -ne 0) { throw 'Native compilation failed.' }
$Binary = Join-Path $Build "$Configuration\TapirAddOn_AC${ArchicadVersion}_Win.apx"
if (-not (Test-Path $Binary)) { throw "No add-on produced at $Binary" }
$Package = Join-Path $Root "dist\Tapir_1.8.0_zone-fix-20261017.2_AC${ArchicadVersion}_Windows.zip"
New-Item (Split-Path $Package -Parent) -ItemType Directory -Force | Out-Null
Compress-Archive -Path $Binary -DestinationPath $Package -Force
Get-FileHash $Binary -Algorithm SHA256
Write-Output "Windows add-on package: $Package"
