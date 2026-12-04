@echo off
setlocal
msbuild "%~dp0ConsoleApplication_ConsoleGame.vcxproj" /m /p:Configuration=Debug /p:Platform=x64
exit /b %errorlevel%
