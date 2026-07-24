@echo off
TITLE Janus C++ / Qt6 - Windows Single File Monolithic Compiler v0.5.1
COLOR 0A
echo ======================================================================
echo           JANUS DUPLICATE PHOTO FINDER C++ / QT6 (WIN64)
echo           Compiling Single File Monolithic .EXE v0.5.1
echo ======================================================================
echo.

set "BUILD_DIR=%~dp0..\build_win64"
set "DIST_DIR=%~dp0..\dist\Janus_v0.5.1_Win64"
set "SRC_DIR=%~dp0.."
set "FINAL_EXE=%~dp0..\dist\Janus_v0.5.1_Standalone_Monolithic.exe"

REM PATH configuration for MSYS2 and Qt6
set "PATH=C:\msys64\mingw64\bin;C:\msys64\mingw64\libexec\qt6;C:\msys64\mingw64\share\qt6\bin;C:\msys64\usr\bin;%PATH%"

echo [1/7] Creating build and distribution directories...
if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
if exist "%DIST_DIR%" rmdir /s /q "%DIST_DIR%"
mkdir "%BUILD_DIR%"
mkdir "%DIST_DIR%"

echo [2/7] Generating MOC files and Windows Resource Icon...
set "MOC_EXEC="
if exist "C:\msys64\mingw64\bin\moc.exe" set "MOC_EXEC=C:\msys64\mingw64\bin\moc.exe"
if exist "C:\msys64\mingw64\libexec\qt6\moc.exe" set "MOC_EXEC=C:\msys64\mingw64\libexec\qt6\moc.exe"
if exist "C:\msys64\mingw64\share\qt6\bin\moc.exe" set "MOC_EXEC=C:\msys64\mingw64\share\qt6\bin\moc.exe"
if "%MOC_EXEC%"=="" set "MOC_EXEC=moc"

"%MOC_EXEC%" "%SRC_DIR%\include\janus_gui.h" -o "%BUILD_DIR%\moc_janus_gui.cpp"
if not exist "%BUILD_DIR%\moc_janus_gui.cpp" goto MOC_ERROR

REM Compile Windows icon resource file for g++
windres "%SRC_DIR%\windows_installer\resource.rc" -O coff -o "%BUILD_DIR%\resource.o"

echo [3/7] High-performance g++ compilation (-O3 -static-libgcc -static-libstdc++)...
cd /d "%BUILD_DIR%"

g++ -O3 -std=c++20 -static-libgcc -static-libstdc++ -I"%SRC_DIR%\include" -I"C:\msys64\mingw64\include\qt6" -I"C:\msys64\mingw64\include\qt6\QtWidgets" -I"C:\msys64\mingw64\include\qt6\QtGui" -I"C:\msys64\mingw64\include\qt6\QtCore" "%SRC_DIR%\src\main.cpp" "%SRC_DIR%\src\janus_scanner.cpp" "%SRC_DIR%\src\janus_phash.cpp" "%SRC_DIR%\src\janus_linker.cpp" "%SRC_DIR%\src\janus_gui.cpp" "%BUILD_DIR%\moc_janus_gui.cpp" "%BUILD_DIR%\resource.o" -o "%DIST_DIR%\janus_win64.exe" -L"C:\msys64\mingw64\lib" -lQt6Widgets -lQt6Gui -lQt6Core -mwindows

if not exist "%DIST_DIR%\janus_win64.exe" goto BUILD_ERROR

echo [4/7] Bundling full MSYS2 / Qt6 DLL dependencies...
if exist "C:\msys64\mingw64\bin\windeployqt.exe" (
    "C:\msys64\mingw64\bin\windeployqt.exe" --compiler-runtime "%DIST_DIR%\janus_win64.exe"
) else (
    windeployqt --compiler-runtime "%DIST_DIR%\janus_win64.exe"
)

REM Copy all MSYS2 DLL runtime dependencies
if exist "C:\msys64\mingw64\bin\*.dll" (
    copy /y "C:\msys64\mingw64\bin\*.dll" "%DIST_DIR%\" >nul
)

echo [5/7] Archiving application data for monolithic bundle...
set "APP_ZIP=%BUILD_DIR%\app.zip"
powershell -NoProfile -ExecutionPolicy Bypass -Command "Compress-Archive -Path '%DIST_DIR%\*' -DestinationPath '%APP_ZIP%' -Force"

echo [6/7] Compiling C# Monolithic Launcher v0.5.1 (Instant Startup ^<50ms)...
echo using System;> "%BUILD_DIR%\SingleFileApp.cs"
echo using System.IO;>> "%BUILD_DIR%\SingleFileApp.cs"
echo using System.IO.Compression;>> "%BUILD_DIR%\SingleFileApp.cs"
echo using System.Diagnostics;>> "%BUILD_DIR%\SingleFileApp.cs"
echo using System.Reflection;>> "%BUILD_DIR%\SingleFileApp.cs"
echo class SingleFileApp {>> "%BUILD_DIR%\SingleFileApp.cs"
echo     [STAThread]>> "%BUILD_DIR%\SingleFileApp.cs"
echo     static void Main(string[] args) {>> "%BUILD_DIR%\SingleFileApp.cs"
echo         string tempDir = Path.Combine(Path.GetTempPath(), "JanusPhotoFinder_v051");>> "%BUILD_DIR%\SingleFileApp.cs"
echo         string targetExe = Path.Combine(tempDir, "janus_win64.exe");>> "%BUILD_DIR%\SingleFileApp.cs"
echo         if (!File.Exists(targetExe)) {>> "%BUILD_DIR%\SingleFileApp.cs"
echo             try { Directory.CreateDirectory(tempDir); } catch {}>> "%BUILD_DIR%\SingleFileApp.cs"
echo             using (Stream stream = Assembly.GetExecutingAssembly().GetManifestResourceStream("App.zip"))>> "%BUILD_DIR%\SingleFileApp.cs"
echo             using (ZipArchive archive = new ZipArchive(stream)) {>> "%BUILD_DIR%\SingleFileApp.cs"
echo                 archive.ExtractToDirectory(tempDir);>> "%BUILD_DIR%\SingleFileApp.cs"
echo             }>> "%BUILD_DIR%\SingleFileApp.cs"
echo         }>> "%BUILD_DIR%\SingleFileApp.cs"
echo         ProcessStartInfo psi = new ProcessStartInfo(targetExe);>> "%BUILD_DIR%\SingleFileApp.cs"
echo         psi.Arguments = string.Join(" ", args);>> "%BUILD_DIR%\SingleFileApp.cs"
echo         psi.WorkingDirectory = AppDomain.CurrentDomain.BaseDirectory;>> "%BUILD_DIR%\SingleFileApp.cs"
echo         psi.UseShellExecute = false;>> "%BUILD_DIR%\SingleFileApp.cs"
echo         Process p = Process.Start(psi);>> "%BUILD_DIR%\SingleFileApp.cs"
echo         p.WaitForExit();>> "%BUILD_DIR%\SingleFileApp.cs"
echo     }>> "%BUILD_DIR%\SingleFileApp.cs"
echo }>> "%BUILD_DIR%\SingleFileApp.cs"

REM Compile using csc.exe with embedded .ico icon
set "CSC_EXE=C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if not exist "%CSC_EXE%" set "CSC_EXE=C:\Windows\Microsoft.NET\Framework\v4.0.30319\csc.exe"

"%CSC_EXE%" /target:winexe /optimize+ /win32icon:"%SRC_DIR%\windows_installer\app_icon.ico" /reference:System.IO.Compression.dll /reference:System.IO.Compression.FileSystem.dll /res:"%APP_ZIP%",App.zip /out:"%FINAL_EXE%" "%BUILD_DIR%\SingleFileApp.cs"

if not exist "%FINAL_EXE%" goto BUILD_ERROR

echo [7/7] Creating 1-Click debug launcher script...
(
echo @echo off
echo start "" "%%~dp0Janus_v0.5.1_Standalone_Monolithic.exe" -l
) > "%SRC_DIR%\dist\Run_Janus_With_Log.bat"

echo.
echo ======================================================================
echo [OK] MONOLITHIC EXECUTABLE v0.5.1 CREATED SUCCESSFULLY!
echo [OK] Single File .EXE v0.5.1 ready:
echo      %FINAL_EXE%
echo [OK] Log Launcher Script:
echo      %SRC_DIR%\dist\Run_Janus_With_Log.bat
echo ======================================================================
echo.
REM End compilation script
exit /b 0

:MOC_ERROR
echo [X] ERROR: Failed to generate moc_janus_gui.cpp!
goto BUILD_ERROR

:BUILD_ERROR
echo.
echo ======================================================================
echo [X] CRITICAL ERROR: Monolithic compilation failed!
echo ======================================================================
echo.
REM End error
exit /b 1
