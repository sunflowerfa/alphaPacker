<#
.SYNOPSIS
    OBS Alpha Packer Build Script for Windows

.DESCRIPTION
    Builds and optionally installs the OBS Alpha Packer plugin.

.PARAMETER Install
    Install the plugin to OBS after building

.PARAMETER OBSPath
    Path to OBS Studio installation (default: auto-detect)

.EXAMPLE
    .\build.ps1
    .\build.ps1 -Install
    .\build.ps1 -Install -OBSPath "D:\OBS Studio"
#>

param(
    [switch]$Install,
    [string]$OBSPath = ""
)

$ErrorActionPreference = "Stop"

# M12: Check cmake exists
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    Write-Error "cmake is required but not found. Please install CMake first."
    exit 1
}

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$BuildDir = Join-Path $ScriptDir "build"

# Find OBS installation
function Find-OBS {
    $searchPaths = @(
        "C:\Program Files\obs-studio",
        "$env:ProgramFiles\obs-studio",
        "${env:ProgramFiles(x86)}\obs-studio"
    )

    foreach ($path in $searchPaths) {
        # OBS < 30 uses bin\64bit\, OBS 30+ uses bin\
        if (Test-Path "$path\bin\64bit\obs64.exe") {
            return $path
        } elseif (Test-Path "$path\bin\obs64.exe") {
            return $path
        }
    }
    return $null
}

# Auto-detect OBS path if not provided
if (-not $OBSPath) {
    $OBSPath = Find-OBS
    if (-not $OBSPath) {
        Write-Error "OBS Studio not found. Please specify -OBSPath parameter."
        exit 1
    }
}

Write-Host ""
Write-Host "=== Building OBS Alpha Packer ===" -ForegroundColor Cyan
Write-Host "OBS Path: $OBSPath"
Write-Host ""

# Create build directory
if (-not (Test-Path $BuildDir)) {
    New-Item -ItemType Directory -Path $BuildDir | Out-Null
}

Push-Location $BuildDir

try {
    # Configure with CMake
    Write-Host "Configuring..." -ForegroundColor Yellow
    cmake .. -G "Visual Studio 17 2022" -A x64 -DOBS_DIR="$OBSPath"

    if ($LASTEXITCODE -ne 0) {
        # Try VS 2019 if 2022 not found
        Write-Host "Trying Visual Studio 2019..." -ForegroundColor Yellow
        cmake .. -G "Visual Studio 16 2019" -A x64 -DOBS_DIR="$OBSPath"

        if ($LASTEXITCODE -ne 0) {
            Write-Error "CMake configuration failed with both VS 2022 and VS 2019"
            exit 1
        }
    }

    # Build
    Write-Host ""
    Write-Host "Building..." -ForegroundColor Yellow
    cmake --build . --config Release

    if ($LASTEXITCODE -ne 0) {
        Write-Error "Build failed!"
        exit 1
    }

    Write-Host ""
    Write-Host "=== Build Complete ===" -ForegroundColor Green

    # Install if requested
    if ($Install) {
        Write-Host ""
        Write-Host "=== Installing ===" -ForegroundColor Cyan

        # Check for admin privileges to determine install location
        $isAdmin = ([Security.Principal.WindowsPrincipal] [Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
        if ($isAdmin) {
            $PluginDir = "$env:ProgramData\obs-studio\plugins\obs-alpha-packer"
        } else {
            $PluginDir = "$env:APPDATA\obs-studio\plugins\obs-alpha-packer"
            Write-Host "Installing to user directory (no admin privileges): $PluginDir"
        }
        $BinDir = Join-Path $PluginDir "bin\64bit"
        $DataDir = Join-Path $PluginDir "data"

        # Create directories
        New-Item -ItemType Directory -Path $BinDir -Force | Out-Null
        New-Item -ItemType Directory -Path "$DataDir\locale" -Force | Out-Null

        # Copy DLL
        $DllPath = Join-Path $BuildDir "Release\obs-alpha-packer.dll"
        if (Test-Path $DllPath) {
            Copy-Item $DllPath $BinDir -Force
            Write-Host "Installed: bin\64bit\obs-alpha-packer.dll"
        } else {
            Write-Warning "DLL not found at: $DllPath"
        }

        # Copy data files
        Copy-Item "$ScriptDir\data\alpha-packer.effect" $DataDir -Force
        Write-Host "Installed: data\alpha-packer.effect"

        Copy-Item "$ScriptDir\data\locale\*.ini" "$DataDir\locale\" -Force
        Write-Host "Installed: data\locale\*.ini"

        Write-Host ""
        Write-Host "=== Installation Complete ===" -ForegroundColor Green
        Write-Host "Plugin installed to: $PluginDir"
        Write-Host "Restart OBS to load the plugin."
    }

} finally {
    Pop-Location
}
