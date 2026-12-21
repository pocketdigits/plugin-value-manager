@echo off
rem Baut Plugin Value Manager (Release) mit den Visual Studio Build Tools + NMake.
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR (
  echo Visual Studio Build Tools mit C++ wurden nicht gefunden.
  exit /b 1
)
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set "PATH=%ProgramFiles%\CMake\bin;%PATH%"
cd /d "%~dp0"
rem Optionaler Parameter: Build-Ordner (kurzer Pfad, falls das Projekt sehr tief liegt)
set "BUILD_DIR=%~1"
if not defined BUILD_DIR set "BUILD_DIR=build-nmake"
rem Optional: bereits entpacktes JUCE verwenden (set JUCE_DIR=C:\pfad\zu\JUCE-8.0.4)
set "JUCE_ARG="
if defined JUCE_DIR set "JUCE_ARG=-DFETCHCONTENT_SOURCE_DIR_JUCE=%JUCE_DIR%"
cmake -S . -B "%BUILD_DIR%" -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release %JUCE_ARG% || exit /b 1
cmake --build "%BUILD_DIR%" || exit /b 1
echo.
echo Fertig: %BUILD_DIR%\PluginValueManager_artefacts\Release\VST3\Plugin Value Manager.vst3
