@echo off
REM Copy Qt DLLs and platform plugins next to the EXE
setlocal
if "%QTDIR%"=="" set QTDIR=C:\Qt\6.12.1\mingw_64
set EXE=build-release\FKGamesPackStudio.exe
if not exist "%EXE%" (
  echo EXE not found. Build first.
  exit /b 1
)
"%QTDIR%\bin\windeployqt.exe" --release --compiler-runtime "%EXE%"
echo Deploy finished. Distribute the whole build-release folder.
