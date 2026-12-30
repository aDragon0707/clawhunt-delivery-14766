@echo off
setlocal
pushd "%~dp0.."
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VCROOT=%%i"
call "%VCROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 2
if not exist Local mkdir Local
cl /nologo /O2 /fp:precise /std:c++17 /W4 /EHsc /MT /utf-8 /IReference\Source\BayLight\Sim /FoLocal\ Tests\Record.cpp /FeLocal\Record.exe
if errorlevel 1 exit /b 3
Local\Record.exe >Local\Candidate.inl
exit /b %errorlevel%
