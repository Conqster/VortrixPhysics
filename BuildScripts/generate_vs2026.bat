@echo off

cmake --preset vs2026-x64 -S "%~dp0.."

if errorlevel 1 (
	echo CMake configuration failed!
	pause
	exit /b 1
)

echo Build Complete; Open build/vs2026-x64

explorer "%~dp0..\build\vs2026-x64"

pause