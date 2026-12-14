@echo off
setlocal
cd /d "%~dp0.."
where cl >nul 2>nul
if errorlevel 1 (
    echo Run from an x64 Native Tools Command Prompt for Visual Studio.
    exit /b 1
)
if not exist build mkdir build
lib /nologo /machine:x64 /def:sdk\vicehook\ViceHook.def /out:build\ViceHook.lib || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /MT /LD /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS ^
   /I sdk\vicehook\inc /I mod\src /Fo:build\ mod\src\*.cpp ^
   /link /MACHINE:X64 /OPT:REF build\ViceHook.lib user32.lib winmm.lib /OUT:build\GtaIVLoadingVI.asi
exit /b %errorlevel%
