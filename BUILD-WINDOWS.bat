@echo off
setlocal EnableExtensions
cd /d "%~dp0"
echo.
echo ATRANIUM METAL EQ PRO - Windows x64 VST3 build
echo =================================================
where cmake >nul 2>nul
if errorlevel 1 (
  echo CMake 3.22 or newer is required. Install CMake and add it to PATH.
  goto :fail
)
if not exist "vendor\JUCE\CMakeLists.txt" (
  where git >nul 2>nul
  if errorlevel 1 (
    echo Git for Windows is required unless JUCE is placed in vendor\JUCE.
    goto :fail
  )
)
echo Configure with Visual Studio 2022 x64...
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto :fail
cmake --build build --config Release --target CoreTests
if errorlevel 1 goto :fail
ctest --test-dir build -C Release --output-on-failure
if errorlevel 1 goto :fail
cmake --build build --config Release --target AtraniumMetalEQ_VST3
if errorlevel 1 goto :fail
set "BUNDLE=build\AtraniumMetalEQ_artefacts\Release\VST3\Atranium Metal EQ Pro.vst3"
if not exist "%BUNDLE%\Contents\x86_64-win\Atranium Metal EQ Pro.vst3" (
  echo Build did not produce the expected 64-bit VST3 bundle.
  goto :fail
)
if not exist "dist" mkdir "dist"
robocopy "%BUNDLE%" "dist\Atranium Metal EQ Pro.vst3" /E /R:2 /W:1
if errorlevel 8 goto :fail
echo.
echo Build completed. Your VST3 is in:
echo "%CD%\dist\Atranium Metal EQ Pro.vst3"
echo Run INSTALL-VST3.bat as Administrator to install it.
pause
exit /b 0
:fail
echo.
echo Build failed. Read the error above. See README.md for prerequisites.
pause
exit /b 1
