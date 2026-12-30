@echo off
setlocal
pushd "%~dp0.."
call Tests\BuildLocal.cmd %*
if errorlevel 1 exit /b 2
if not exist Local\Frames mkdir Local\Frames
Local\Survey.exe Local\Frames\Survey.bmp
if errorlevel 1 exit /b 3
Local\Check.exe Local\trace.csv
if errorlevel 1 exit /b 4
Local\Frames.exe Local\Frames
if errorlevel 1 exit /b 5
echo ALL LOCAL TESTS PASSED
popd
exit /b 0
