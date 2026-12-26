@echo off
REM FKGames Pack Studio — Qt 6.12.1 MinGW 64-bit Release build
REM Requires: Qt 6.12.1 MinGW 64-bit, CMake, MinGW on PATH
setlocal
if "%QTDIR%"=="" set QTDIR=C:\Qt\6.12.1\mingw_64
if not exist "%QTDIR%\bin\qmake.exe" (
  echo Qt not found at %QTDIR%
  echo Set QTDIR to your Qt 6.12.1 MinGW 64-bit directory.
  exit /b 1
)
set PATH=%QTDIR%\bin;C:\Qt\Tools\mingw1310_64\bin;%PATH%
if not exist build-release mkdir build-release
cd build-release
cmake -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QTDIR%" ..
if errorlevel 1 exit /b 1
cmake --build . --config Release
if errorlevel 1 exit /b 1
echo Build finished.
