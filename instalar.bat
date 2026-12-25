@echo off
net session >nul 2>&1
if errorlevel 1 (echo Haga clic derecho en instalar.bat y elija "Ejecutar como administrador". & pause & exit /b 1)
set "DEST=%CommonProgramFiles%\VST3\REMOVER VOZ Y COROS PREMIUN - J.L.vst3"
xcopy /E /I /Y "%~dp0REMOVER VOZ Y COROS PREMIUN - J.L.vst3" "%DEST%"
if errorlevel 1 (echo No se pudo copiar el plugin.) else (echo Plugin instalado. Abra Audition y busque plug-ins nuevos.)
pause
