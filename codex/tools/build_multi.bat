@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
pushd "%~dp0"
if not exist ..\obj mkdir ..\obj
cl /nologo /std:c++17 /EHsc /W4 /utf-8 /MT /O2 /I ..\skeleton\include ..\skeleton\src\model.cpp ..\skeleton\src\types.cpp multi.cpp /Fe:..\bin\multi.exe /Fo:..\obj\
popd
