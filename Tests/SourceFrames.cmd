@echo off
setlocal
pushd "%~dp0.."
set "VCROOT=%~1"
if not defined VCROOT for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VCROOT=%%i"
if not exist "%VCROOT%\VC\Auxiliary\Build\vcvars64.bat" exit /b 1
call "%VCROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 2
if not exist Local\Art mkdir Local\Art
set "ARGS=/std:c++17 /nologo /O2 /fp:precise /W4 /EHsc /utf-8 /MT"
cl %ARGS% /DBAY_TOUR /IStarter\Source\BayLab\Sim /FoLocal\Art\Tour.obj Tests\SourceFrames.cpp /FeLocal\Art\Tour.exe
if errorlevel 1 exit /b 3
cl %ARGS% /IReference\Source\BayLight\Sim /FoLocal\Art\Race.obj Tests\SourceFrames.cpp /FeLocal\Art\Race.exe
if errorlevel 1 exit /b 4
Local\Art\Tour.exe
if errorlevel 1 exit /b 5
Local\Art\Race.exe
if errorlevel 1 exit /b 6
popd
exit /b 0
