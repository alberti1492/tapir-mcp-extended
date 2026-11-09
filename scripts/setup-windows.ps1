[CmdletBinding()]
param([string]$Python = 'py', [int]$Port = 19723, [ValidateSet('1.8.0','1.9.0','99.0')][string]$CatalogVersion = '99.0')
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Server = Join-Path $Root 'mcp-server'
$VenvPython = Join-Path $Server '.venv\Scripts\python.exe'
if (-not (Test-Path $VenvPython)) {
    if ($Python -eq 'py') { & $Python -3.12 -m venv (Join-Path $Server '.venv') }
    else { & $Python -m venv (Join-Path $Server '.venv') }
    if ($LASTEXITCODE -ne 0) { throw 'Python 3.12 is required. Install it or pass -Python C:\path\python.exe.' }
}
& $VenvPython -m pip install --require-hashes -r (Join-Path $Server 'requirements.lock.txt')
if ($LASTEXITCODE -ne 0) { throw 'Dependency installation failed.' }
& $VenvPython -m pip install --no-deps --no-build-isolation $Server
if ($LASTEXITCODE -ne 0) { throw 'MCP package installation failed.' }
& $VenvPython -m pytest (Join-Path $Server 'tests') -q
if ($LASTEXITCODE -ne 0) { throw 'MCP verification tests failed.' }
Write-Output ''
Write-Output 'MCP installed. Add this server entry to your client:'
& $VenvPython (Join-Path $Server 'scripts\install_codex_config.py')
Write-Output "[mcp_servers.archicad-mcp.env]"
Write-Output "TAPIR_MCP_CATALOG_VERSION = `"$CatalogVersion`""
Write-Output "# Use discovery to confirm the Archicad port; previous target was $Port."
Write-Output ''
Write-Output 'Install the matching Windows .apx in Archicad Add-On Manager, then restart the MCP host.'
