@echo off
rem Try Overfall on this computer: updates the clone, builds Overfall, opens the VIBE FM emulator with it.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\Try-Overfall.ps1" %*
