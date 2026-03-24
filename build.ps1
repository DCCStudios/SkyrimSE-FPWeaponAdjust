# Build script for FPWeaponAdjust
# Run this from PowerShell to build the plugin

param(
    [switch]$Clean,
    [switch]$Configure,
    [ValidateSet("Release", "Debug")]
    [string]$Config = "Release"
)

# Set required environment variables if not already set
if (-not $env:VCPKG_ROOT) {
    $env:VCPKG_ROOT = "E:\Skyrim Animation\SKSE\PluginTemplate\vcpkg"
}

if (-not $env:VCToolsVersion) {
    $env:VCToolsVersion = "14.44.35207"
}

# Add CMake to PATH if not present
$cmakePath = "C:\Program Files\CMake\bin"
if ($env:Path -notlike "*$cmakePath*") {
    $env:Path = "$cmakePath;$env:Path"
}

$preset = if ($Config -eq "Debug") { "debug" } else { "release" }
$buildDir = "build/$preset"

Write-Host "Building FPWeaponAdjust ($Config)..." -ForegroundColor Cyan
Write-Host "VCPKG_ROOT: $env:VCPKG_ROOT"
Write-Host "VCToolsVersion: $env:VCToolsVersion"

if ($Clean) {
    Write-Host "Cleaning build directory..." -ForegroundColor Yellow
    Remove-Item -Recurse -Force $buildDir -ErrorAction SilentlyContinue
    $Configure = $true
}

if ($Configure -or -not (Test-Path "$buildDir/CMakeCache.txt")) {
    Write-Host "Configuring..." -ForegroundColor Yellow
    cmake --preset $preset
    if ($LASTEXITCODE -ne 0) {
        Write-Host "Configure failed!" -ForegroundColor Red
        exit 1
    }
}

Write-Host "Building..." -ForegroundColor Yellow
cmake --build $buildDir --config $Config

if ($LASTEXITCODE -eq 0) {
    Write-Host "`nBuild successful!" -ForegroundColor Green
    Write-Host "Output: Compile\SKSE\Plugins\FPWeaponAdjust.dll"
} else {
    Write-Host "`nBuild failed!" -ForegroundColor Red
    exit 1
}











