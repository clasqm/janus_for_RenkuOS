@echo off
TITLE Janus C++ / Qt6 - Windows Single File Monolithic Compiler v0.5.0
COLOR 0A
echo ======================================================================
echo           JANUS DUPLICATE PHOTO FINDER C++ / QT6 (WIN64)
echo           Compilazione Eseguibile Singolo Monolitico .EXE v0.5.0
echo ======================================================================
echo.

set "BUILD_DIR=%~dp0..\build_win64"
set "DIST_DIR=%~dp0..\dist\Janus_v0.5.0_Win64"
set "SRC_DIR=%~dp0.."
set "FINAL_EXE=%~dp0..\dist\Janus_v0.5.0_Standalone_Monolithic.exe"

REM Configurazione esaustiva del PATH per MSYS2 e Qt6
set "PATH=C:\msys64\mingw64\bin;C:\msys64\mingw64\libexec\qt6;C:\msys64\mingw64\share\qt6\bin;C:\msys64\usr\bin;%PATH%"

echo [1/7] Creazione cartelle di build e distribuzione...
if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
if exist "%DIST_DIR%" rmdir /s /q "%DIST_DIR%"
mkdir "%BUILD_DIR%"
mkdir "%DIST_DIR%"

echo [2/7] Generazione file MOC ed Icona di Risorsa Windows...
set "MOC_EXEC="
if exist "C:\msys64\mingw64\bin\moc.exe" set "MOC_EXEC=C:\msys64\mingw64\bin\moc.exe"
if exist "C:\msys64\mingw64\libexec\qt6\moc.exe" set "MOC_EXEC=C:\msys64\mingw64\libexec\qt6\moc.exe"
if exist "C:\msys64\mingw64\share\qt6\bin\moc.exe" set "MOC_EXEC=C:\msys64\mingw64\share\qt6\bin\moc.exe"
if "%MOC_EXEC%"=="" set "MOC_EXEC=moc"

"%MOC_EXEC%" "%SRC_DIR%\include\janus_gui.h" -o "%BUILD_DIR%\moc_janus_gui.cpp"
if not exist "%BUILD_DIR%\moc_janus_gui.cpp" goto MOC_ERROR

REM Compilazione risorsa icona .ico per g++
windres "%SRC_DIR%\windows_installer\resource.rc" -O coff -o "%BUILD_DIR%\resource.o"

echo [3/7] Compilazione g++ ad alte prestazioni (-O3 -static-libgcc -static-libstdc++)...
cd /d "%BUILD_DIR%"

g++ -O3 -std=c++20 -static-libgcc -static-libstdc++ -I"%SRC_DIR%\include" -I"C:\msys64\mingw64\include\qt6" -I"C:\msys64\mingw64\include\qt6\QtWidgets" -I"C:\msys64\mingw64\include\qt6\QtGui" -I"C:\msys64\mingw64\include\qt6\QtCore" "%SRC_DIR%\src\main.cpp" "%SRC_DIR%\src\janus_scanner.cpp" "%SRC_DIR%\src\janus_phash.cpp" "%SRC_DIR%\src\janus_linker.cpp" "%SRC_DIR%\src\janus_gui.cpp" "%BUILD_DIR%\moc_janus_gui.cpp" "%BUILD_DIR%\resource.o" -o "%DIST_DIR%\janus_win64.exe" -L"C:\msys64\mingw64\lib" -lQt6Widgets -lQt6Gui -lQt6Core -mwindows

if not exist "%DIST_DIR%\janus_win64.exe" goto BUILD_ERROR

echo [4/7] Integrazione ed inclusione COMPLETA di tutte le DLL MSYS2 / Qt6...
if exist "C:\msys64\mingw64\bin\windeployqt.exe" (
    "C:\msys64\mingw64\bin\windeployqt.exe" --compiler-runtime "%DIST_DIR%\janus_win64.exe"
) else (
    windeployqt --compiler-runtime "%DIST_DIR%\janus_win64.exe"
)

REM Copia universale di TUTTE le librerie DLL presenti in MSYS2 (libicu, libb2, libdouble-conversion, libpcre2, ecc.)
if exist "C:\msys64\mingw64\bin\*.dll" (
    copy /y "C:\msys64\mingw64\bin\*.dll" "%DIST_DIR%\" >nul
)

echo [5/7] Archiviazione dei dati applicazione per il bundle monolitico...
set "APP_ZIP=%BUILD_DIR%\app.zip"
powershell -NoProfile -ExecutionPolicy Bypass -Command "Compress-Archive -Path '%DIST_DIR%\*' -DestinationPath '%APP_ZIP%' -Force"

echo [6/7] Compilazione del Launcher C# Monolitico v0.5.0 (Avvio Istantaneo in ^<50ms)...
echo using System;> "%BUILD_DIR%\SingleFileApp.cs"
echo using System.IO;>> "%BUILD_DIR%\SingleFileApp.cs"
echo using System.IO.Compression;>> "%BUILD_DIR%\SingleFileApp.cs"
echo using System.Diagnostics;>> "%BUILD_DIR%\SingleFileApp.cs"
echo using System.Reflection;>> "%BUILD_DIR%\SingleFileApp.cs"
echo class SingleFileApp {>> "%BUILD_DIR%\SingleFileApp.cs"
echo     [STAThread]>> "%BUILD_DIR%\SingleFileApp.cs"
echo     static void Main(string[] args) {>> "%BUILD_DIR%\SingleFileApp.cs"
echo         string tempDir = Path.Combine(Path.GetTempPath(), "JanusPhotoFinder_v050");>> "%BUILD_DIR%\SingleFileApp.cs"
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

REM Compilazione con csc.exe ed embedding dell'icona .ico
set "CSC_EXE=C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if not exist "%CSC_EXE%" set "CSC_EXE=C:\Windows\Microsoft.NET\Framework\v4.0.30319\csc.exe"

"%CSC_EXE%" /target:winexe /optimize+ /win32icon:"%SRC_DIR%\windows_installer\app_icon.ico" /reference:System.IO.Compression.dll /reference:System.IO.Compression.FileSystem.dll /res:"%APP_ZIP%",App.zip /out:"%FINAL_EXE%" "%BUILD_DIR%\SingleFileApp.cs"

if not exist "%FINAL_EXE%" goto BUILD_ERROR

echo [7/7] Creazione dello script di avvio debug monolitico 1-Click...
(
echo @echo off
echo start "" "%%~dp0Janus_v0.5.0_Standalone_Monolithic.exe" -l
) > "%SRC_DIR%\dist\Avvia_Janus_Con_Log.bat"

echo.
echo ======================================================================
echo [OK] ESEGUIBILE MONOLITICO v0.5.0 CREATO CON SUCCESSO!
echo [OK] File Singolo .EXE v0.5.0 pronto:
echo      %FINAL_EXE%
echo [OK] Script di Avvio con Log:
echo      %SRC_DIR%\dist\Avvia_Janus_Con_Log.bat
echo ======================================================================
echo.
REM Fine script di compilazione monolitica
exit /b 0

:MOC_ERROR
echo [X] ERRORE: Impossibile generare moc_janus_gui.cpp!
goto BUILD_ERROR

:BUILD_ERROR
echo.
echo ======================================================================
echo [X] ERRORE CRITICO: Compilazione monolitica fallita!
echo ======================================================================
echo.
REM Fine errore
exit /b 1
