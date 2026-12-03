@echo off
setlocal
cd /d "%~dp0.."
set "OUT=%~1"
if not defined OUT exit /b 2
if not exist "%OUT%" mkdir "%OUT%"
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /fp:strict /EHsc /W4 /O2 /MT work\probe_derived_normal_player_limit_reference.cpp /Fo"%OUT%\derived_normal_player_limit_reference_x86.obj" /Fe"%OUT%\derived_normal_player_limit_reference_x86.exe" /link Advapi32.lib /STACK:8388608 /MANIFEST:EMBED /MANIFESTUAC:"level='asInvoker' uiAccess='false'" > "%OUT%\build.log" 2>&1
if errorlevel 1 exit /b 1
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /fp:strict /EHsc /W4 /O2 /MT work\probe_derived_normal_player_limit_native.cpp /Fo"%OUT%\normal_player_limit_native_x64.obj" /Fe"%OUT%\normal_player_limit_native_x64.exe" /link /STACK:8388608 /MANIFEST:EMBED /MANIFESTUAC:"level='asInvoker' uiAccess='false'" > "%OUT%\native-build.log" 2>&1
exit /b %ERRORLEVEL%
