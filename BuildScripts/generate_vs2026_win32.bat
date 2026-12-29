@echo off

cmake --preset vs2026-win32 -S "%~dp0.."

if errorlevel 1 (
	echo CMake configuration failed!
	pause
	exit /b 1
)

echo Build Complete; Open build/vs2026-win32

explorer "%~dp0..\build\vs2026-win32"

pause