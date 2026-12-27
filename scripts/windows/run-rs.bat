@echo off
rem Real Steel: paths from this file's folder (%~dp0), wherever linuxloader is.
cd /d "%~dp0games\RealSteel"
"%~dp0linuxloader.exe" -c "%~dp0linuxloader.ini" -g "%~dp0games\RealSteel" > "%~dp0rs-run.log" 2>&1
echo exit=%errorlevel% >> "%~dp0rs-run.log"
