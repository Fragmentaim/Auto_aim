@echo off
setlocal enabledelayedexpansion
echo "==========================================="
echo "Building YOLO Aim Assistant with vcpkg"
echo "==========================================="

:: 1. Locate Visual Studio and setup environment
set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%vswhere%" (
    echo "ERROR: vswhere.exe not found! Please install Visual Studio 2019/2022 with C++ desktop development."
    pause
    exit /b 1
)

for /f "usebackq tokens=*" %%i in (`"%vswhere%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    set "vsPath=%%i"
)

if "%vsPath%"=="" (
    echo "ERROR: Visual Studio with C++ tools not found!"
    pause
    exit /b 1
)

set "vcvars=%vsPath%\VC\Auxiliary\Build\vcvarsall.bat"
if exist "%vcvars%" (
    echo "Setting up MSVC environment..."
    call "%vcvars%" x64
) else (
    echo "ERROR: vcvarsall.bat not found at %vcvars%"
    pause
    exit /b 1
)

:: 2. Check for CMake
where cmake >nul 2>nul
if %ERRORLEVEL% neq 0 (
    echo "ERROR: cmake is not installed or not in PATH! Please install CMake and add it to your system PATH."
    pause
    exit /b 1
)

:: 3. Setup vcpkg
set VCPKG_ROOT=C:\vcpkg
if not exist "%VCPKG_ROOT%\vcpkg.exe" (
    echo "vcpkg not found at C:\vcpkg."
    echo "Downloading and bootstrapping vcpkg locally..."
    if not exist "vcpkg" (
        git clone https://github.com/microsoft/vcpkg.git
        cd vcpkg
        call bootstrap-vcpkg.bat
        cd ..
    )
    set VCPKG_ROOT=%CD%\vcpkg
)

echo "Using vcpkg at %VCPKG_ROOT%"

:: 4. Install dependencies via vcpkg
echo "Installing dependencies (OpenCV, ONNXRuntime with TensorRT & OpenVINO)..."
call "%VCPKG_ROOT%\vcpkg.exe" install --triplet x64-windows

:: 5. Generate CMake project
echo "Generating CMake project..."
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" -A x64
if %ERRORLEVEL% neq 0 (
    echo "CMake generation failed!"
    pause
    exit /b 1
)

:: 6. Build the project
echo "Building the executable..."
cmake --build build --config Release
if %ERRORLEVEL% neq 0 (
    echo "Build failed!"
    pause
    exit /b 1
)

echo "==========================================="
echo "Build finished! Executable is located in build/Release/"
echo "Please make sure your ONNX model and IbInputSimulator.dll are in the same folder as the .exe"
pause
