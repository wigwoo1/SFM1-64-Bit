@echo off
setlocal
cd /d "%~dp0.."
set "OUT=%~1"
if not defined OUT exit /b 2
if not exist "%OUT%" mkdir "%OUT%"
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /fp:strict /EHsc /W4 /O2 work\probe_public_rules_creation_owned.cpp /Fo"%OUT%\public_rules_creation_owned_x64.obj" /Fe"%OUT%\public_rules_creation_owned_x64.exe" /link /STACK:8388608 /MANIFEST:EMBED /MANIFESTUAC:"level='asInvoker' uiAccess='false'" > "%OUT%\build.log" 2>&1
exit /b %ERRORLEVEL%
