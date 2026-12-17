@echo off
rem build.cmd <uitvoermap> [icoon.ico]: hook.dll, run.exe (tests) en start.exe (starter voor de ene .exe)
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" x86 >nul
if not exist "%~1" mkdir "%~1"
pushd "%~1"
cl /nologo /O2 /MT /EHsc /W3 /LD "%~dp0hook.cpp" /Fe:hook.dll /link user32.lib ws2_32.lib winmm.lib gdi32.lib || exit /b 1
cl /nologo /O2 /MT /EHsc /W3 "%~dp0run.cpp" /Fe:run.exe /link user32.lib || exit /b 1
set RES=
copy /y "%~dp0version.rc.in" start.rc >nul
if not "%~2"=="" copy /y "%~2" game.ico >nul && echo 1 ICON "game.ico">> start.rc
rc /nologo /i "%~dp0." start.rc || exit /b 1
set RES=start.res
set RESPLAIN=
copy /y "%~dp0version.rc.in" start-plain.rc >nul
rc /nologo /i "%~dp0." start-plain.rc || exit /b 1
set RESPLAIN=start-plain.res
cl /nologo /O2 /MT /EHsc /W3 /DUNICODE "%~dp0start.cpp" %RESPLAIN% /Fe:start-plain.exe /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTUAC:"level='asInvoker' uiAccess='false'" user32.lib shell32.lib winhttp.lib bcrypt.lib || exit /b 1
cl /nologo /O2 /MT /EHsc /W3 /DUNICODE "%~dp0start.cpp" %RES% /Fe:start.exe /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTUAC:"level='asInvoker' uiAccess='false'" user32.lib shell32.lib winhttp.lib bcrypt.lib || exit /b 1
popd
