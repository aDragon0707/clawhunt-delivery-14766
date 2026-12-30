@echo off
setlocal
pushd "%~dp0.."
set "VCROOT=%~1"
if not defined VCROOT for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VCROOT=%%i"
if not exist "%VCROOT%\VC\Auxiliary\Build\vcvars64.bat" (echo ERROR: MSVC x64 unavailable & exit /b 2)
call "%VCROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 2
if not exist "Local" mkdir "Local"
set "FLAGS=/std:c++17 /nologo /O2 /fp:precise /W4 /EHsc /utf-8 /MT /IReference\Source\BayLight\Sim /FoLocal\"
cl /std:c++17 /nologo /O2 /fp:precise /W4 /EHsc /utf-8 /MT /IStarter\Source\BayLab\Sim /FoLocal\ Tests\Survey.cpp /FeLocal\Survey.exe
if errorlevel 1 exit /b 3
cl %FLAGS% Tests\Check.cpp /FeLocal\Check.exe
if errorlevel 1 exit /b 3
cl %FLAGS% Tests\Frames.cpp /FeLocal\Frames.exe
if errorlevel 1 exit /b 4
cl %FLAGS% Tests\Drive.cpp user32.lib gdi32.lib /FeLocal\Drive.exe /link /SUBSYSTEM:WINDOWS
if errorlevel 1 exit /b 4
popd
exit /b 0
