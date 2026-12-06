@echo off
setlocal EnableExtensions

rem ============================================================================
rem  build.bat - script for building the notick application.
rem
rem  Usage:
rem    build.bat              build Release (build\release)
rem    build.bat debug        build Debug   (build\debug)
rem    build.bat clean        delete build directories
rem    build.bat package      Release build + windeployqt -> dist\notick
rem
rem  Toolchain paths can be overridden with environment variables:
rem    QT_DIR, MINGW_DIR, CMAKE_EXE, NINJA_EXE
rem ============================================================================

set "PROJECT_DIR=%~dp0"
set "MODE=release"
set "ACTION=build"

:parse_args
if "%~1"=="" goto args_done
if /I "%~1"=="debug"   set "MODE=debug"
if /I "%~1"=="release" set "MODE=release"
if /I "%~1"=="clean"   set "ACTION=clean"
if /I "%~1"=="package" set "ACTION=package"
shift
goto parse_args
:args_done
if "%ACTION%"=="package" set "MODE=release"

rem --- CMake build type must be properly cased (Debug/Release) ---------------
if "%MODE%"=="debug" (set "BUILD_TYPE=Debug") else (set "BUILD_TYPE=Release")

rem --- Toolchain locations (override via environment variables if needed) -----
if not defined QT_DIR     set "QT_DIR=C:\Qt\6.12.1\mingw_64"
if not defined MINGW_DIR  set "MINGW_DIR=C:\Qt\Tools\mingw1510_64"
if not defined CMAKE_EXE  set "CMAKE_EXE=cmake"
if not defined NINJA_EXE  set "NINJA_EXE=ninja"

if not exist "%QT_DIR%\bin\qmake.exe" (
    echo [ERROR] Qt not found: "%QT_DIR%"
    echo         Set QT_DIR to your Qt kit, e.g. set QT_DIR=C:\Qt\6.12.1\mingw_64
    exit /b 1
)
if not exist "%MINGW_DIR%\bin\g++.exe" (
    echo [ERROR] MinGW not found: "%MINGW_DIR%"
    echo         Set MINGW_DIR to your MinGW toolchain directory.
    exit /b 1
)

rem --- The MinGW bin directory MUST be on PATH: cc1plus.exe needs
rem --- libwinpthread-1.dll from there, otherwise it fails silently.
set "PATH=%MINGW_DIR%\bin;%QT_DIR%\bin;%PATH%"

if "%ACTION%"=="clean" goto clean

rem --- Configure on first build of this mode --------------------------------
rem build.ninja is the marker of a successful configure: a failed configure can
rem still leave a CMakeCache.txt behind, which would make us skip re-configure.
set "BUILD_DIR=%PROJECT_DIR%build\%MODE%"
if not exist "%BUILD_DIR%\build.ninja" (
    echo [CONFIG] Configuring %MODE% build...
    rem NOTE: do NOT append a trailing dot to the build dir path: a path
    rem component like "release." breaks CMake's handling of GENERATED sources
    rem (the .qm translation files) and configure fails with "Cannot find source
    rem file". %PROJECT_DIR% ends with a backslash, so we strip it for -S.
    call "%CMAKE_EXE%" -S "%PROJECT_DIR%." -B "%BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=%BUILD_TYPE% -DCMAKE_C_COMPILER="%MINGW_DIR%\bin\gcc.exe" -DCMAKE_CXX_COMPILER="%MINGW_DIR%\bin\g++.exe" -DCMAKE_MAKE_PROGRAM="%NINJA_EXE%" -DCMAKE_PREFIX_PATH="%QT_DIR%"
    if errorlevel 1 (
        echo [ERROR] CMake configure failed.
        exit /b 1
    )
)

echo [BUILD] Building %MODE%...
call "%CMAKE_EXE%" --build "%BUILD_DIR%"
if errorlevel 1 (
    echo [ERROR] Build failed.
    exit /b 1
)

echo.
echo [OK] Executable: %BUILD_DIR%\notick.exe
if "%ACTION%"=="package" goto package
exit /b 0

:package
echo [PACKAGE] Deploying to dist\notick...
set "DIST_DIR=%PROJECT_DIR%dist\notick"
if exist "%DIST_DIR%" rmdir /s /q "%DIST_DIR%"
mkdir "%DIST_DIR%" || exit /b 1
copy /Y "%BUILD_DIR%\notick.exe" "%DIST_DIR%\" >nul || exit /b 1

call "%QT_DIR%\bin\windeployqt.exe" --release --no-translations --no-system-d3d-compiler --no-opengl-sw --qmldir "%PROJECT_DIR%qml" "%DIST_DIR%\notick.exe"
if errorlevel 1 (
    echo [ERROR] windeployqt failed.
    exit /b 1
)

rem --- Runtime assets: embedding model + tokenizer ----------------------------
mkdir "%DIST_DIR%\search-model" || exit /b 1
for %%F in (model.onnx sentencepiece.bpe.model onnxruntime.dll onnxruntime_providers_shared.dll) do (
    copy /Y "%BUILD_DIR%\search-model\%%F" "%DIST_DIR%\search-model\" >nul || exit /b 1
)

echo.
echo [OK] Package ready: %DIST_DIR%
exit /b 0

:clean
echo [CLEAN] Removing build directories...
if exist "%PROJECT_DIR%build" rmdir /s /q "%PROJECT_DIR%build"
echo [OK] Clean done.
exit /b 0
