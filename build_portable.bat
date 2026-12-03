@echo off
setlocal EnableDelayedExpansion
chcp 65001 >nul

set "PORT_DIR=%~dp0"
if "%PORT_DIR:~-1%"=="\" set "PORT_DIR=%PORT_DIR:~0,-1%"
for %%I in ("%PORT_DIR%\..") do set "REPO_DIR=%%~fI"
for %%I in ("%REPO_DIR%\..") do set "ROOT_DIR=%%~fI"

set "OUT_ROOT=%PORT_DIR%\dist"
if /I "%M11_STANDALONE_DIST%" NEQ "1" (
    if exist "%REPO_DIR%\Mountains11_MFC.exe" set "OUT_ROOT=%ROOT_DIR%\dist"
)

set "DIST_DIR=%OUT_ROOT%\MountainsLab_Portable"
set "ASSETS_DIR=%DIST_DIR%\assets"
set "SAMPLES_DST=%DIST_DIR%\samples"
set "OBJ_DIR=%PORT_DIR%\obj_x64r"

rem --- Auto-detect Visual Studio 2022+ (any edition, any drive) ---
set "VS_READY="
if /I "%VSCMD_ARG_TGT_ARCH%"=="x64" (
    where cl.exe >nul 2>&1
    if not errorlevel 1 set "VS_READY=1"
)

if not defined VS_READY (
    set "VS_ROOT="
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if exist "!VSWHERE!" (
        for /f "usebackq delims=" %%I in (`"!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
            if not defined VS_ROOT set "VS_ROOT=%%I"
        )
    )
    if not defined VS_ROOT (
        for %%P in (
            "%ProgramFiles%\Microsoft Visual Studio\2022\Community"
            "%ProgramFiles%\Microsoft Visual Studio\2022\Professional"
            "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise"
            "%ProgramFiles%\Microsoft Visual Studio\2022\BuildTools"
        ) do (
            if not defined VS_ROOT if exist "%%~P\VC\Auxiliary\Build\vcvars64.bat" set "VS_ROOT=%%~P"
        )
    )
    if not defined VS_ROOT (
        echo [ERROR] Visual Studio 2022+ C++ x64 build tools not found.
        echo         Please install "Desktop development with C++" and "C++ MFC" via Visual Studio Installer.
        exit /b 1
    )
    set "VCVARS=!VS_ROOT!\VC\Auxiliary\Build\vcvars64.bat"
    if not exist "!VCVARS!" (
        echo [ERROR] vcvars64.bat not found: "!VCVARS!"
        exit /b 1
    )
    call "!VCVARS!" >nul
    if errorlevel 1 (
        echo [ERROR] Failed to initialize VS x64 Release environment.
        exit /b 1
    )
)

if not exist "%VCToolsInstallDir%atlmfc\include\afxwin.h" (
    echo [ERROR] ATL/MFC headers not found: "%VCToolsInstallDir%atlmfc\include\afxwin.h"
    echo         Open Visual Studio Installer -^> Modify -^> Individual components -^> check:
    echo         "C++ MFC for latest v143 build tools (x86 & x64)" ^(适用于最新 v143 生成工具的 C++ MFC^).
    exit /b 1
)

rem --- Locate MSVC x64 Redistributable dynamically ---
set "VCREDIST="
if defined VCToolsRedistDir if exist "%VCToolsRedistDir%x64" (
    set "VCREDIST=%VCToolsRedistDir%x64"
)
if not defined VCREDIST if defined VSINSTALLDIR (
    for /d %%D in ("%VSINSTALLDIR%VC\Redist\MSVC\14.*") do (
        if exist "%%~fD\x64" set "VCREDIST=%%~fD\x64"
    )
)

REM Stop ONLY MountainsLab11_Portable.exe before relinking (NEVER touch Mountains.exe or Mountains11_MFC.exe)
taskkill /F /IM MountainsLab11_Portable.exe >nul 2>&1

if not exist "%OBJ_DIR%" mkdir "%OBJ_DIR%"
if not exist "%DIST_DIR%" mkdir "%DIST_DIR%"
if not exist "%ASSETS_DIR%" mkdir "%ASSETS_DIR%"
if not exist "%SAMPLES_DST%" mkdir "%SAMPLES_DST%"

pushd "%PORT_DIR%"

echo [1/6] Compiling portable_cpp_ref.cpp (Release x64)...
cl.exe /nologo /W3 /MD /O2 /DNDEBUG /LD /EHsc /std:c++17 /utf-8 ^
    /Fo"%OBJ_DIR%\portable_cpp_ref.obj" ^
    "%PORT_DIR%\core\portable_cpp_ref.cpp" ^
    /Fe:"%DIST_DIR%\mountains_cpp_ref.dll" ^
    /link /NOLOGO /OPT:REF /OPT:ICF /IMPLIB:"%OBJ_DIR%\mountains_cpp_ref.lib"
if errorlevel 1 (
    popd
    exit /b 1
)

echo [2/6] Compiling resources (Portable.rc)...
rc.exe /nologo /DUNICODE /D_UNICODE /DNDEBUG /D_AFXDLL /I"%PORT_DIR%" /fo "%OBJ_DIR%\Portable.res" "%PORT_DIR%\Portable.rc"
if errorlevel 1 (
    popd
    exit /b 1
)

set "CL_FLAGS=/nologo /W3 /MD /O2 /DNDEBUG /D_AFXDLL /DUNICODE /D_UNICODE /DNOMINMAX /D_WIN32_WINNT=0x0A00 /EHsc /std:c++17 /utf-8 /I"%PORT_DIR%""

echo [3/6] Compiling PortableApp / PortableDocView / PortableMainFrm (Release x64)...
cl.exe /c %CL_FLAGS% /Fo"%OBJ_DIR%\\" "%PORT_DIR%\PortableApp.cpp" "%PORT_DIR%\PortableDocView.cpp" "%PORT_DIR%\PortableMainFrm.cpp"
if errorlevel 1 (
    popd
    exit /b 1
)

echo [4/6] Linking MountainsLab11_Portable.exe (Pure Release x64)...
link.exe /nologo /OPT:REF /OPT:ICF /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup ^
    /MANIFEST:EMBED /MANIFESTINPUT:"%PORT_DIR%\Portable.manifest" ^
    /OUT:"%DIST_DIR%\MountainsLab11_Portable.exe" ^
    /IMPLIB:"%OBJ_DIR%\MountainsLab11_Portable.lib" ^
    "%OBJ_DIR%\PortableApp.obj" ^
    "%OBJ_DIR%\PortableDocView.obj" ^
    "%OBJ_DIR%\PortableMainFrm.obj" ^
    "%OBJ_DIR%\Portable.res" ^
    gdiplus.lib opengl32.lib comdlg32.lib dwmapi.lib ole32.lib oleaut32.lib uuid.lib advapi32.lib shell32.lib
if errorlevel 1 (
    popd
    exit /b 1
)

popd

echo [5/6] Packaging VC++ x64 Redist, self-contained assets and samples...
if defined VCREDIST (
    for /d %%D in ("%VCREDIST%\Microsoft.VC14*.CRT") do (
        copy /Y "%%~fD\*.dll" "%DIST_DIR%\" >nul
    )
    for /d %%D in ("%VCREDIST%\Microsoft.VC14*.MFC") do (
        if exist "%%~fD\mfc140u.dll" copy /Y "%%~fD\mfc140u.dll" "%DIST_DIR%\" >nul
    )
    for /d %%D in ("%VCREDIST%\Microsoft.VC14*.MFCLOC") do (
        if exist "%%~fD\mfc140chs.dll" copy /Y "%%~fD\mfc140chs.dll" "%DIST_DIR%\" >nul
        if exist "%%~fD\mfc140enu.dll" copy /Y "%%~fD\mfc140enu.dll" "%DIST_DIR%\" >nul
    )
)

if exist "%PORT_DIR%\assets\*" xcopy /E /I /Y "%PORT_DIR%\assets\*" "%ASSETS_DIR%\" >nul
if exist "%PORT_DIR%\samples\*" xcopy /E /I /Y "%PORT_DIR%\samples\*" "%SAMPLES_DST%\" >nul

del /Q "%ASSETS_DIR%\lead32.dll" "%ASSETS_DIR%\ISO5436_2_XML.dll" "%ASSETS_DIR%\NSFNidDll64.dll" "%DIST_DIR%\*.lib" "%DIST_DIR%\*.exp" >nul 2>&1

echo [6/6] Updating portable launchers, README and clean ZIP archive...
copy /Y "%PORT_DIR%\使用说明_README.txt" "%DIST_DIR%\使用说明_README.txt" >nul
> "%DIST_DIR%\启动分析软件.bat" (
    echo @echo off
    echo start "" "%%~dp0MountainsLab11_Portable.exe" %%*
)

powershell -NoProfile -ExecutionPolicy Bypass -Command "Compress-Archive -Path '%DIST_DIR%' -DestinationPath '%OUT_ROOT%\MountainsLab_Portable.zip' -Force"
if errorlevel 1 (
    echo [ERROR] Failed to create "%OUT_ROOT%\MountainsLab_Portable.zip"
    exit /b 1
)

echo [OK] Built "%DIST_DIR%\MountainsLab11_Portable.exe" and "%OUT_ROOT%\MountainsLab_Portable.zip"
exit /b 0
