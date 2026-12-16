# Dot-source this script from PowerShell to use the exact vcpkg revision for this shell.
# Does not change an existing user installation of vcpkg.
param([string]$Destination = (Join-Path $env:LOCALAPPDATA 'OGraphics/vcpkg'))
$ErrorActionPreference = 'Stop'
$Policy = Get-Content (Join-Path $PSScriptRoot '../dependency-versions.json') -Raw | ConvertFrom-Json
$Revision = $Policy.'builtin-baseline'
$Destination = Join-Path $Destination $Revision
if (-not (Test-Path (Join-Path $Destination '.git'))) {
    New-Item -ItemType Directory -Force -Path (Split-Path $Destination -Parent) | Out-Null
    git clone --no-checkout https://github.com/microsoft/vcpkg.git $Destination
    if ($LASTEXITCODE -ne 0) { throw 'vcpkg clone failed' }
}
$Head = git -C $Destination rev-parse HEAD
if ($LASTEXITCODE -ne 0 -or $Head -ne $Revision) {
    git -C $Destination checkout --detach $Revision
    if ($LASTEXITCODE -ne 0) { throw 'vcpkg checkout failed' }
}
if (-not (Test-Path (Join-Path $Destination 'vcpkg.exe'))) {
    & (Join-Path $Destination 'bootstrap-vcpkg.bat') -disableMetrics
    if ($LASTEXITCODE -ne 0) { throw 'vcpkg bootstrap failed' }
}
$env:VCPKG_ROOT = (Resolve-Path $Destination).Path
Write-Host "VCPKG_ROOT=$env:VCPKG_ROOT"
