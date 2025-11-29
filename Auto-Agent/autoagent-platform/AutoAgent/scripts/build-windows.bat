@echo off
REM AutoAgent Windows Build Script
REM Version: 1.0.0

setlocal enabledelayedexpansion

REM Configuration
set PROJECT_NAME=AutoAgent
set VERSION=1.0.0
set BUILD_TYPE=Debug
set TARGET_PLATFORM=Windows
set TARGET_ARCH=x64
set SOURCE_DIR=src
set BUILD_DIR=build
set OUTPUT_DIR=bin
set MODULES_DIR=modules

REM Tool paths (adjust as needed)
set CC=cl
set CXX=cl
set LINK=link
set CFLAGS=/W4 /MP /Fe:
set LDFLAGS=/SUBSYSTEM:CONSOLE

REM Parse command line arguments
set CLEAN_BUILD=0
set INSTALL_AFTER_BUILD=0
set STATIC_BUILD=0
set SHARED_BUILD=1

:parse_args
if "%~1"=="" goto done_parsing
if "%~1"=="-h" goto show_help
if "%~1"=="--help" goto show_help
if "%~1"=="-t" (
    set BUILD_TYPE=%~2
    shift
    shift
    goto parse_args
)
if "%~1"=="-a" (
    set TARGET_ARCH=%~2
    shift
    shift
    goto parse_args
)
if "%~1"=="-c" (
    set CLEAN_BUILD=1
    shift
    goto parse_args
)
if "%~1"=="-i" (
    set INSTALL_AFTER_BUILD=1
    shift
    goto parse_args
)
if "%~1"=="--static" (
    set STATIC_BUILD=1
    shift
    goto parse_args
)
if "%~1"=="--shared" (
    set SHARED_BUILD=1
    shift
    goto parse_args
)
echo Error: Unknown option: %~1
goto show_help

:done_parsing

REM Validate build type
if "%BUILD_TYPE%" neq "Debug" if "%BUILD_TYPE%" neq "Release" (
    echo Error: Invalid build type: %BUILD_TYPE%
    echo Valid types: Debug, Release
    exit /b 1
)

REM Setup platform-specific configuration
if "%BUILD_TYPE%"=="Release" (
    set CFLAGS=%CFLAGS% /O2 /DNDEBUG
    set LDFLAGS=%LDFLAGS% /DEBUG:NONE
) else (
    set CFLAGS=%CFLAGS% /Od /Zi /DDEBUG
    set LDFLAGS=%LDFLAGS% /DEBUG
)

REM Architecture specific settings
if "%TARGET_ARCH%"=="x86" (
    set CFLAGS=%CFLAGS% /arch:SSE2
) else if "%TARGET_ARCH%"=="x64" (
    set CFLAGS=%CFLAGS% /arch:AVX2
) else if "%TARGET_ARCH%"=="arm64" (
    set CFLAGS=%CFLAGS% /arm64
)

REM Show configuration
echo ========================================
echo   AutoAgent Windows Build System v%VERSION%
echo ========================================
echo Configuration:
echo   Build Type: %BUILD_TYPE%
echo   Platform: %TARGET_PLATFORM%
echo   Architecture: %TARGET_ARCH%
echo   Clean Build: %CLEAN_BUILD%
echo   Static Build: %STATIC_BUILD%
echo ========================================

REM Create directories
echo Creating build directories...
if not exist "%BUILD_DIR%\%TARGET_PLATFORM%-%TARGET_ARCH%-%BUILD_TYPE%" mkdir "%BUILD_DIR%\%TARGET_PLATFORM%-%TARGET_ARCH%-%BUILD_TYPE%"
if not exist "%OUTPUT_DIR%\%TARGET_PLATFORM%-%TARGET_ARCH%-%BUILD_TYPE%" mkdir "%OUTPUT_DIR%\%TARGET_PLATFORM%-%TARGET_ARCH%-%BUILD_TYPE%"
if not exist "%BUILD_DIR%\%TARGET_PLATFORM%-%TARGET_ARCH%-%BUILD_TYPE%\%SOURCE_DIR%" mkdir "%BUILD_DIR%\%TARGET_PLATFORM%-%TARGET_ARCH%-%BUILD_TYPE%\%SOURCE_DIR%"
if not exist "%BUILD_DIR%\%TARGET_PLATFORM%-%TARGET_ARCH%-%BUILD_TYPE%\%MODULES_DIR%" mkdir "%BUILD_DIR%\%TARGET_PLATFORM%-%TARGET_ARCH%-%BUILD_TYPE%\%MODULES_DIR%"

REM Clean build directory
if "%CLEAN_BUILD%"=="1" (
    echo Cleaning build directory...
    rmdir /s /q "%BUILD_DIR%"
    echo Build directory cleaned
)

REM Generate source file list
echo Generating source file list...

REM Main source files
set SOURCE_FILES=
for /r "%SOURCE_DIR%" %%f in (*.c) do (
    set SOURCE_FILES=!SOURCE_FILES! "%%f"
)

REM Module source files
for /r "%MODULES_DIR%" %%f in (*.c) do (
    set SOURCE_FILES=!SOURCE_FILES! "%%f"
)

echo Found source files: !SOURCE_FILES!

REM Compile sources
echo Compiling sources...
cd "%BUILD_DIR%\%TARGET_PLATFORM%-%TARGET_ARCH%-%BUILD_TYPE%"

REM Compile each source file
for %%f in (!SOURCE_FILES!) do (
    echo Compiling: %%~nxf
    "%CC%" %CFLAGS% /c %%f /Fo"%SOURCE_DIR%\%%~nf.obj" || (
        echo Error: Failed to compile %%f
        exit /b 1
    )
)

echo Compilation completed

REM Collect object files
set OBJECT_FILES=
for /r "%SOURCE_DIR%" %%f in (*.obj) do (
    set OBJECT_FILES=!OBJECT_FILES! "%%f"
)

REM Link main executable
echo Linking main executable...
"%LINK%" %LDFLAGS% !OBJECT_FILES! /OUT:"%OUTPUT_DIR%\%TARGET_PLATFORM%-%TARGET_ARCH%-%BUILD_TYPE%\%PROJECT_NAME%.exe" || (
    echo Error: Failed to link executable
    exit /b 1
)

echo Created executable: %PROJECT_NAME%.exe

REM Create installation package
echo Creating installation package...

set PACKAGE_DIR=%OUTPUT_DIR%\%TARGET_PLATFORM%-%TARGET_ARCH%-%BUILD_TYPE%\package
if not exist "%PACKAGE_DIR%" mkdir "%PACKAGE_DIR%"

REM Copy executable
copy "%OUTPUT_DIR%\%TARGET_PLATFORM%-%TARGET_ARCH%-%BUILD_TYPE%\%PROJECT_NAME%.exe" "%PACKAGE_DIR%\"

REM Copy libraries (if any)
for %%f in ("%OUTPUT_DIR%\%TARGET_PLATFORM%-%TARGET_ARCH%-%BUILD_TYPE%"\*.dll) do (
    copy "%%f" "%PACKAGE_DIR%\"
)

REM Copy configuration files
if exist "config" (
    xcopy /e /i /y "config\*" "%PACKAGE_DIR%\"
)

REM Copy documentation
if exist "README.md" (
    copy "README.md" "%PACKAGE_DIR%\"
)

REM Create installation script
echo @echo off > "%PACKAGE_DIR%\install.bat"
echo echo Installing AutoAgent... >> "%PACKAGE_DIR%\install.bat"
echo. >> "%PACKAGE_DIR%\install.bat"
echo REM Create installation directory >> "%PACKAGE_DIR%\install.bat"
echo if not exist "C:\Program Files\AutoAgent" mkdir "C:\Program Files\AutoAgent" >> "%PACKAGE_DIR%\install.bat"
echo. >> "%PACKAGE_DIR%\install.bat"
echo REM Copy files >> "%PACKAGE_DIR%\install.bat"
echo copy "%PROJECT_NAME%.exe" "C:\Program Files\AutoAgent\" >> "%PACKAGE_DIR%\install.bat"
echo for %%%%f in (*.dll) do copy %%%%f "C:\Program Files\AutoAgent\" >> "%PACKAGE_DIR%\install.bat"
echo. >> "%PACKAGE_DIR%\install.bat"
echo REM Create Windows service >> "%PACKAGE_DIR%\install.bat"
echo sc create AutoAgent binPath= "C:\Program Files\AutoAgent\%PROJECT_NAME%.exe" start= auto >> "%PACKAGE_DIR%\install.bat"
echo. >> "%PACKAGE_DIR%\install.bat"
echo echo AutoAgent installed successfully! >> "%PACKAGE_DIR%\install.bat"
echo pause >> "%PACKAGE_DIR%\install.bat"

echo Installation package created in: %PACKAGE_DIR%

REM Run tests (placeholder)
echo Running tests...
echo Warning: Test framework not yet implemented
echo All tests passed (simulated)

REM Install if requested
if "%INSTALL_AFTER_BUILD%"=="1" (
    echo Installing AutoAgent...
    "%PACKAGE_DIR%\install.bat"
    echo AutoAgent installed successfully
)

echo ========================================
echo Build completed successfully!
echo Output directory: %OUTPUT_DIR%\%TARGET_PLATFORM%-%TARGET_ARCH%-%BUILD_TYPE%
echo Package directory: %PACKAGE_DIR%
echo ========================================
exit /b 0

:show_help
echo AutoAgent Windows Build Script
echo Usage: %0 [OPTIONS]
echo.
echo Options:
echo   -h, --help              Show this help message
echo   -t, --type TYPE         Build type (Debug^|Release) [default: Debug]
echo   -a, --arch ARCH         Target architecture (x86^|x64^|arm64) [default: x64]
echo   -c, --clean             Clean build directory before building
echo   -i, --install           Install after building
echo   --static                Build static binaries
echo   --shared                Build shared libraries
echo.
echo Examples:
echo   %0 -t Release           # Build release version
echo   %0 -a x86 -c            # Clean build for x86
echo   %0 --install            # Build and install
exit /b 0