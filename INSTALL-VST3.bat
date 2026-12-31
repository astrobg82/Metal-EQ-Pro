@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "SOURCE=%CD%\dist\Atranium Metal EQ Pro.vst3"
set "DEST=%CommonProgramFiles%\VST3\Atranium Metal EQ Pro.vst3"
if not exist "%SOURCE%\Contents\x86_64-win\Atranium Metal EQ Pro.vst3" (
  echo Run BUILD-WINDOWS.bat first. No compiled x64 VST3 has been found.
  pause
  exit /b 1
)
echo Close Fender Studio Pro and any other DAW before installing.
if exist "%DEST%" (
  echo An installed version already exists. Matching files will be replaced.
)
echo Install to "%DEST%"?
choice /c YN /n /m "[Y/N] "
if errorlevel 2 exit /b 0
robocopy "%SOURCE%" "%DEST%" /E /R:2 /W:1
if errorlevel 8 (
  echo Installation failed. Right-click INSTALL-VST3.bat and Run as administrator.
  pause
  exit /b 1
)
echo Installed. Open Fender Studio Pro and rescan VST3 plug-ins if necessary.
pause
