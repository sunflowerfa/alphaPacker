<#
.SYNOPSIS
    Build installer for OBS Alpha Packer

.DESCRIPTION
    1. Builds the plugin
    2. Prepares installer files
    3. Runs Inno Setup to create installer

.PARAMETER SkipBuild
    Skip building the plugin (use existing build)

.EXAMPLE
    .\build-installer.ps1
    .\build-installer.ps1 -SkipBuild
#>

param(
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$RootDir = Split-Path -Parent $ScriptDir
$BuildDir = Join-Path $RootDir "build"
$InstallerDir = $ScriptDir
$FilesDir = Join-Path $InstallerDir "files"

Write-Host ""
Write-Host "=== OBS Alpha Packer Installer Builder ===" -ForegroundColor Cyan
Write-Host ""

# Find Inno Setup
$InnoSetupPath = $null
$InnoSearchPaths = @(
    "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
    "$env:ProgramFiles\Inno Setup 6\ISCC.exe",
    "${env:ProgramFiles(x86)}\Inno Setup 5\ISCC.exe"
)

foreach ($path in $InnoSearchPaths) {
    if (Test-Path $path) {
        $InnoSetupPath = $path
        break
    }
}

if (-not $InnoSetupPath) {
    Write-Error @"
Inno Setup not found!
Please install Inno Setup 6 from: https://jrsoftware.org/isdl.php
"@
    exit 1
}

Write-Host "Inno Setup: $InnoSetupPath" -ForegroundColor Green

# Build plugin if needed
if (-not $SkipBuild) {
    Write-Host ""
    Write-Host "Building plugin..." -ForegroundColor Yellow
    Push-Location $RootDir
    try {
        & .\build.ps1
        if ($LASTEXITCODE -ne 0) {
            Write-Error "Build failed!"
            exit 1
        }
    } finally {
        Pop-Location
    }
}

# Check if DLL exists
$DllPath = Join-Path $BuildDir "Release\obs-alpha-packer.dll"
if (-not (Test-Path $DllPath)) {
    Write-Error "Plugin DLL not found at: $DllPath`nPlease build the plugin first."
    exit 1
}

# Prepare installer files
Write-Host ""
Write-Host "Preparing installer files..." -ForegroundColor Yellow

# Clean and create files directory
if (Test-Path $FilesDir) {
    Remove-Item -Recurse -Force $FilesDir
}
New-Item -ItemType Directory -Path $FilesDir -Force | Out-Null
New-Item -ItemType Directory -Path "$FilesDir\data\locale" -Force | Out-Null

# Copy files
Copy-Item $DllPath $FilesDir
Write-Host "  Copied: obs-alpha-packer.dll"

Copy-Item "$RootDir\data\alpha-packer.effect" "$FilesDir\data\"
Write-Host "  Copied: alpha-packer.effect"

Copy-Item "$RootDir\data\locale\*.ini" "$FilesDir\data\locale\"
Write-Host "  Copied: locale files"

# Check for icon, create placeholder if not exists
$IconPath = Join-Path $InstallerDir "icon.ico"
if (-not (Test-Path $IconPath)) {
    Write-Host ""
    Write-Host "Warning: icon.ico not found, installer will use default icon" -ForegroundColor Yellow
    Write-Host "  Add a 256x256 .ico file as: installer\icon.ico" -ForegroundColor Yellow

    # Remove icon reference from .iss file temporarily for build
    $IssContent = Get-Content "$InstallerDir\obs-alpha-packer.iss" -Raw
    $IssContent = $IssContent -replace 'SetupIconFile=icon.ico', '; SetupIconFile=icon.ico'
    $IssContent | Set-Content "$InstallerDir\obs-alpha-packer.iss" -NoNewline
}

# Create output directory
$OutputDir = Join-Path $InstallerDir "output"
if (-not (Test-Path $OutputDir)) {
    New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}

# Run Inno Setup
Write-Host ""
Write-Host "Building installer..." -ForegroundColor Yellow
& $InnoSetupPath "$InstallerDir\obs-alpha-packer.iss"

if ($LASTEXITCODE -ne 0) {
    Write-Error "Inno Setup failed!"
    exit 1
}

Write-Host ""
Write-Host "=== Installer Created ===" -ForegroundColor Green
Write-Host "Output: $OutputDir\OBS-Alpha-Packer-Setup-*.exe"
Write-Host ""

# List created files
Get-ChildItem $OutputDir -Filter "*.exe" | ForEach-Object {
    Write-Host "  $($_.Name) ($([math]::Round($_.Length / 1MB, 2)) MB)" -ForegroundColor Cyan
}
