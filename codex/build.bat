@echo off
rem Builds bin\codex.exe, a single self-contained binary.
rem Needs only the MSVC command line tools; no CMake, no extra runtime DLLs.

setlocal
set "ROOT=%~dp0"
set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"

if not exist "%VCVARS%" (
    echo Could not find vcvars64.bat at "%VCVARS%".
    exit /b 1
)

call "%VCVARS%" >nul || exit /b 1

if not exist "%ROOT%bin" mkdir "%ROOT%bin"
if exist "%ROOT%obj" rmdir /s /q "%ROOT%obj"
mkdir "%ROOT%obj"
pushd "%ROOT%"

cl /nologo /std:c++17 /EHsc /W4 /utf-8 /MT /O2 /I skeleton\include ^
   skeleton\src\*.cpp /Fe:bin\codex.exe /Fo:obj\

set "RESULT=%ERRORLEVEL%"
popd

if exist "%ROOT%obj" rmdir /s /q "%ROOT%obj"

if not "%RESULT%"=="0" (
    echo Build failed. If the linker could not open bin\codex.exe, close the running game first.
    exit /b %RESULT%
)
echo Built bin\codex.exe
