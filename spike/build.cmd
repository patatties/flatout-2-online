@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" x86 >nul
if not exist "%~1" mkdir "%~1"
pushd "%~1"
cl /nologo /O2 /MT /EHsc /W3 /LD "%~dp0hook.cpp" /Fe:hook.dll /link user32.lib ws2_32.lib winmm.lib || exit /b 1
cl /nologo /O2 /MT /EHsc /W3 "%~dp0run.cpp" /Fe:run.exe /link user32.lib || exit /b 1
popd
