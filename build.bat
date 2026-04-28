@echo off
setlocal EnableDelayedExpansion

REM ══════════════════════════════════════════════════════════════════════════════
REM   build.bat  —  Mass Madness  (v2 — Enhanced Edition)
REM
REM   New in this build:
REM     + SFML Audio  (-lsfml-audio) — procedural sound effects
REM     + Improved stickman (dot eyes, tapered torso, bent-knee legs)
REM     + Tighter follower orbit (22 vs 42 — compact crowd feel)
REM     + Cleaner menu GUI (real colour names, glass card layout)
REM     + Leader name tags + follower count badges in-game
REM     + Power-up symbol icons (lightning / shield / magnet)
REM     + Team % bars in HUD, smoother camera, screen vignette
REM
REM   Parallel computing flags:
REM     -fopenmp          → OpenMP (agent physics + AI loops)
REM     -DUSE_OPENCL      → OpenCL GPU kernel (optional — needs SDK)
REM ══════════════════════════════════════════════════════════════════════════════

REM ── Paths — adjust if yours differ ──────────────────────────────────────────
set GPP=D:\mingw64\bin\g++.exe
set SFML=D:\SFML-mingw\SFML-3.0.2
set MINGW=D:\mingw64\bin
set OUT=MassMadness.exe

echo =============================================
echo   Building Mass Madness 
echo =============================================

if not exist "%SFML%\include\SFML\Graphics.hpp" (
    echo [ERROR] SFML not found at %SFML%
    echo         Edit GPP / SFML / MINGW paths above.
    pause
    exit /b 1
)

if not exist "%SFML%\include\SFML\Audio.hpp" (
    echo [WARNING] SFML Audio headers not found.
    echo           Sound effects will be disabled.
    echo           Make sure you have the full SFML package.
)

echo Compiling...
if exist "%OUT%" del /Q "%OUT%"

REM ── Main build — with OpenMP + Audio ─────────────────────────────────────────
"%GPP%" -std=c++17 -O2 -fopenmp ^
    src\main.cpp ^
    src\Agent.cpp ^
    src\Simulation.cpp ^
    src\Graphics.cpp ^
    -I include ^
    -I "%SFML%\include" ^
    -L "%SFML%\lib" ^
    -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio ^
    -o "%OUT%"

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo [BUILD FAILED]
    echo   Common fixes:
    echo     1. If OpenMP is missing:   remove -fopenmp above
    echo     2. If sfml-audio missing:  remove -lsfml-audio above
    echo     3. Check GPP / SFML paths at top of this file
    pause
    exit /b 1
)

echo Build SUCCESSFUL!

REM ── Clean old DLLs ────────────────────────────────────────────────────────────
echo Cleaning old DLLs...
del /Q *.dll >nul 2>&1

REM ── Copy SFML DLLs (Graphics + Window + System + Audio) ──────────────────────
echo Copying SFML DLLs...
copy /Y "%SFML%\bin\sfml-graphics-3.dll"  . >nul 2>&1
copy /Y "%SFML%\bin\sfml-window-3.dll"    . >nul 2>&1
copy /Y "%SFML%\bin\sfml-system-3.dll"    . >nul 2>&1
copy /Y "%SFML%\bin\sfml-audio-3.dll"     . >nul 2>&1

REM ── Copy MinGW runtime DLLs ───────────────────────────────────────────────────
echo Copying MinGW runtime DLLs...
copy /Y "%MINGW%\libgcc_s_seh-1.dll"   . >nul 2>&1
copy /Y "%MINGW%\libwinpthread-1.dll"  . >nul 2>&1
copy /Y "%MINGW%\libstdc++-6.dll"      . >nul 2>&1
copy /Y "%MINGW%\libgomp-1.dll"        . >nul 2>&1

echo.
echo =============================================
echo   Parallel computing enabled:
echo     OpenMP  : YES (-fopenmp)
echo     MPI     : Simulated via OpenMP threads
echo     OpenCL  : NO  (add -DUSE_OPENCL to enable)
echo   Audio:
echo     SFML Audio : YES (procedural tones)
echo =============================================
echo.
echo Launching game...
start "" "%CD%\%OUT%"
