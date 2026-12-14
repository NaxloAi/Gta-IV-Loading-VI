@echo off
setlocal
cd /d "%~dp0.."
where cl >nul 2>nul
if errorlevel 1 (
    echo Run from an x64 Native Tools Command Prompt for Visual Studio.
    exit /b 1
)
if not exist build mkdir build
if not exist dist\GtaIVLoadingVI-Payload.zip (
    echo Build the payload first: python tools\build_payload.py --asi dist\GtaIVLoadingVI.asi
    exit /b 1
)
set "PAYLOAD=%CD:\=/%/dist/GtaIVLoadingVI-Payload.zip"
> build\payload.rc echo #include "resource.h"
>> build\payload.rc echo IDR_PAYLOAD RCDATA "%PAYLOAD%"
rc /nologo /i launcher\src /fo build\launcher.res launcher\src\launcher.rc || exit /b 1
rc /nologo /i launcher\src /fo build\payload.res build\payload.rc || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /MT /utf-8 /W3 ^
   /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /D_CRT_SECURE_NO_WARNINGS ^
   /I launcher\src /Fo:build\ ^
   launcher\src\core.cpp launcher\src\win_net.cpp launcher\src\win_main.cpp ^
   /link /MACHINE:X64 /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup /OPT:REF ^
   build\launcher.res build\payload.res ^
   user32.lib gdi32.lib shell32.lib ole32.lib comctl32.lib winhttp.lib ^
   /OUT:dist\GtaIVLoadingVI-Launcher.exe
exit /b %errorlevel%
