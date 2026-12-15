@echo off
rem Builds the terminal game.
rem Needs only the MSVC command line tools; no CMake, no extra runtime DLLs.

setlocal
set "ROOT=%~dp0"

where cl >nul 2>nul
if errorlevel 1 call :findvc
where cl >nul 2>nul
if errorlevel 1 (
    echo Could not find cl.exe. Install the Visual Studio C++ build tools.
    exit /b 1
)

if not exist "%ROOT%bin" mkdir "%ROOT%bin"
if exist "%ROOT%obj" rmdir /s /q "%ROOT%obj"
mkdir "%ROOT%obj"
pushd "%ROOT%"

cl /nologo /std:c++17 /EHsc /W4 /utf-8 /MT /O2 /I skeleton\include ^
   skeleton\src\*.cpp /Fe:bin\codex.exe /Fo:obj\
if errorlevel 1 goto failed

rc /nologo /fo obj\artwork.res desktop\artwork.rc
if errorlevel 1 goto failed

cl /nologo /std:c++17 /EHsc /W4 /utf-8 /MT /O2 /DUNICODE /D_UNICODE ^
   /I skeleton\include desktop\desktop.cpp desktop\match_process.cpp desktop\table_art.cpp ^
   obj\artwork.res /Fe:bin\codex-desktop.exe /Fo:obj\ ^
   /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib gdiplus.lib shlwapi.lib
if errorlevel 1 goto failed

set "RESULT=0"
goto finished

:failed
set "RESULT=%ERRORLEVEL%"
:finished
popd

if exist "%ROOT%obj" rmdir /s /q "%ROOT%obj"

if not "%RESULT%"=="0" (
    echo Build failed. If the linker could not open bin\codex.exe, close the running game first.
    exit /b %RESULT%
)
echo Built bin\codex.exe and bin\codex-desktop.exe
exit /b 0

rem Finds the developer command prompt environment, newest installation first.
:findvc
if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" call "%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if exist "%ProgramFiles%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" call "%ProgramFiles%\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto trypaths
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    if exist "%%i\VC\Auxiliary\Build\vcvars64.bat" call "%%i\VC\Auxiliary\Build\vcvars64.bat" >nul
)
exit /b 0

:trypaths
for %%v in (2022 2019 2017) do (
    for %%e in (Community Professional Enterprise BuildTools) do (
        if exist "%ProgramFiles%\Microsoft Visual Studio\%%v\%%e\VC\Auxiliary\Build\vcvars64.bat" call "%ProgramFiles%\Microsoft Visual Studio\%%v\%%e\VC\Auxiliary\Build\vcvars64.bat" >nul
        if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\%%v\%%e\VC\Auxiliary\Build\vcvars64.bat" call "%ProgramFiles(x86)%\Microsoft Visual Studio\%%v\%%e\VC\Auxiliary\Build\vcvars64.bat" >nul
    )
)
exit /b 0
