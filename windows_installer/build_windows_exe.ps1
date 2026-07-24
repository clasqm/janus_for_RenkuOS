# Janus C++ / Qt6 Windows Automated Build & Packaging Script (PowerShell)
# Requires PowerShell 5.1+

$ErrorActionPreference = "Stop"

Write-Host "======================================================================" -ForegroundColor Green
Write-Host "       JANUS DUPLICATE PHOTO FINDER C++ / QT6 (WIN64 BUILDER)" -ForegroundColor Green
Write-Host "======================================================================" -ForegroundColor Green
Write-Host ""

$RootDir = Resolve-Path "$PSScriptRoot\.."
$BuildDir = "$RootDir\build_win64"
$DistDir = "$RootDir\dist\Janus_v0.2.0_Win64"
$ZipPath = "$RootDir\dist\Janus_v0.2.0_Win64.zip"

Write-Host "[1/5] Checking MinGW-w64 and Qt6 dependencies..." -ForegroundColor Yellow
$gccPath = Get-Command "g++" -ErrorAction SilentlyContinue
if (-not $gccPath) {
    Write-Host "[!] MinGW-w64 not detected in PATH. Checking MSYS2 installation..." -ForegroundColor Cyan
    if (-not (Test-Path "C:\msys64\usr\bin\bash.exe")) {
        Write-Host "[!] Downloading & installing MSYS2 via winget..." -ForegroundColor Cyan
        Start-Process winget -ArgumentList "install MSYS2.MSYS2 --silent --accept-package-agreements --accept-source-agreements" -Wait
    }
    Write-Host "[!] Installing mingw-w64-x86_64-gcc, mingw-w64-x86_64-qt6-base, cmake, make..." -ForegroundColor Cyan
    & "C:\msys64\usr\bin\bash.exe" -lc "pacman -S --noconfirm mingw-w64-x86_64-gcc mingw-w64-x86_64-qt6-base mingw-w64-x86_64-cmake make"
    $env:Path = "C:\msys64\mingw64\bin;" + $env:Path
}

Write-Host "[2/5] Preparing build and dist directories..." -ForegroundColor Yellow
if (Test-Path $BuildDir) { Remove-Item -Recurse -Force $BuildDir }
if (Test-Path $DistDir) { Remove-Item -Recurse -Force $DistDir }
New-Item -ItemType Directory -Path $BuildDir | Out-Null
New-Item -ItemType Directory -Path $DistDir | Out-Null

Write-Host "[3/5] Compiling native C++ executable janus_win64.exe..." -ForegroundColor Yellow
Set-Location $BuildDir
cmake -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release "$RootDir"
mingw32-make -j (Get-CimInstance Win32_ComputerSystem).NumberOfLogicalProcessors

if (Test-Path "$BuildDir\janus_c.exe") {
    Copy-Item "$BuildDir\janus_c.exe" "$DistDir\janus_win64.exe"
} else {
    Write-Error "[X] Build failed! janus_c.exe was not created."
}

Write-Host "[4/5] Running windeployqt to bundle Qt6 DLLs..." -ForegroundColor Yellow
if (Get-Command "windeployqt" -ErrorAction SilentlyContinue) {
    & windeployqt --compiler-runtime "$DistDir\janus_win64.exe"
} elseif (Test-Path "C:\msys64\mingw64\bin\windeployqt.exe") {
    & "C:\msys64\mingw64\bin\windeployqt.exe" --compiler-runtime "$DistDir\janus_win64.exe"
}

Write-Host "[5/5] Creating 1-Click Launchers & Packaging ZIP..." -ForegroundColor Yellow
@"
@echo off
start "" "%~dp0janus_win64.exe" %*
"@ | Out-File -FilePath "$DistDir\Avvia_Janus.bat" -Encoding ascii

@"
@echo off
start "" "%~dp0janus_win64.exe" -l
"@ | Out-File -FilePath "$DistDir\run_with_debug_log.bat" -Encoding ascii

if (Test-Path $ZipPath) { Remove-Item -Force $ZipPath }
Compress-Archive -Path "$DistDir\*" -DestinationPath $ZipPath -Force

Write-Host ""
Write-Host "======================================================================" -ForegroundColor Green
Write-Host "[OK] BUILD & PACKAGING COMPLETE!" -ForegroundColor Green
Write-Host "     Executable: $DistDir\janus_win64.exe" -ForegroundColor Green
Write-Host "     ZIP Archive: $ZipPath" -ForegroundColor Green
Write-Host "======================================================================" -ForegroundColor Green
