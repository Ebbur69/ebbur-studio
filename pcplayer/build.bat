@echo off
rem Makes tools\pcplayer.exe with Visual Studio's C compiler. Run it from anywhere.
setlocal
cd /d "%~dp0"
if not defined VCINSTALLDIR call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
cl /nologo /O2 /MT /W2 win.c console.c /Fo"%TEMP%\\" /Fe..\tools\pcplayer.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib msimg32.lib shell32.lib
