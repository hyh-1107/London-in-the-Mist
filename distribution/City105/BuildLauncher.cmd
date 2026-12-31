@echo off
setlocal
where cl.exe >nul 2>nul || (echo Run this from a Visual Studio x64 Native Tools prompt. & exit /b 1)
where rc.exe >nul 2>nul || (echo Windows SDK not found. & exit /b 1)
if not exist "%~dp0..\..\build\Launcher105" mkdir "%~dp0..\..\build\Launcher105" || exit /b 1
pushd "%~dp0..\..\build\Launcher105" || exit /b 1
echo 1 ICON "..\\..\\Thames\\Build\\Windows\\Application.ico">app105.rc
rc.exe /nologo /fo app105.res app105.rc
if errorlevel 1 goto error
cl.exe /nologo /EHsc /std:c++17 /utf-8 /DUNICODE /D_UNICODE /W4 /O2 /MT /Brepro /Fe:Launch105.exe "..\..\distribution\City105\Launch105.cpp" app105.res user32.lib /link /SUBSYSTEM:WINDOWS /DYNAMICBASE /NXCOMPAT /OPT:REF /OPT:ICF /INCREMENTAL:NO
if errorlevel 1 goto error
popd
exit /b 0
:error
popd
exit /b 1
