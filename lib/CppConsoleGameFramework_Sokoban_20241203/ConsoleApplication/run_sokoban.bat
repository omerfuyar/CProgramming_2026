@echo off
setlocal
set "EXE=%~dp0..\x64\Debug\ConsoleApplication_ConsoleGame.exe"
set "LEVELS=%~dp0levels.txt"
if not exist "%EXE%" (
  echo Build the project first with build.bat.
  exit /b 1
)
if /i "%~1"=="verify" (
  "%EXE%" verify "%LEVELS%"
) else (
  "%EXE%" "%LEVELS%"
)
exit /b %errorlevel%
