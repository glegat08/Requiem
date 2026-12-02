@echo off
cd /d "%~dp0"

cmake -S . -B build -G "Visual Studio 18 2026"
if errorlevel 1 (
	pause
	exit /b 1
)

if exist build\Requiem.slnx (
	start "" build\Requiem.slnx
) else (
	start "" build\Requiem.sln
)