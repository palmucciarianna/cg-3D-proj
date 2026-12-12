@echo off
cd /d "%~dp0"
if exist "build\Release\Interactive3DWorld.exe" (
    "build\Release\Interactive3DWorld.exe"
) else if exist "build\Debug\Interactive3DWorld.exe" (
    "build\Debug\Interactive3DWorld.exe"
) else if exist "build\Interactive3DWorld.exe" (
    "build\Interactive3DWorld.exe"
) else (
    echo Eseguibile non trovato in build\. Compila prima con CMake o Visual Studio.
    pause
)
