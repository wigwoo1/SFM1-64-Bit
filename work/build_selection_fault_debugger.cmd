@echo off
setlocal
cd /d "%~dp0.."
set "OUT=%~1"
if not defined OUT exit /b 2
if not exist "%OUT%" mkdir "%OUT%"
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /W4 /O2 work\probe_selection_fault_debugger.cpp /Fo"%OUT%\fault_debugger.obj" /Fe"%OUT%\fault_debugger.exe" > "%OUT%\debugger-build.local.log" 2>&1
exit /b %ERRORLEVEL%
