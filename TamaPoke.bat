@echo off
REM Doble clic aqui para abrir la consola de TamaPoke (menu interactivo).
REM Windows abre los .ps1 en el Bloc de notas al hacer doble clic, por eso
REM existe este lanzador: llama a PowerShell saltandose la politica de
REM ejecucion solo para este script.
title TamaPoke
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\build_web.ps1"
if errorlevel 1 pause
