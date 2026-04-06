@echo off
echo "==========================================="
echo "Building YOLO Aim Assistant with vcpkg"
echo "==========================================="

:: Check if vcpkg exists in the parent directory or a known location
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

:: Install dependencies via vcpkg
echo "Installing dependencies (OpenCV, ONNXRuntime with TensorRT & OpenVINO)..."
:: This might take a while if not cached
call "%VCPKG_ROOT%\vcpkg.exe" install --triplet x64-windows

:: Generate CMake project
echo "Generating CMake project..."
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" -A x64

:: Build the project
echo "Building the executable..."
cmake --build build --config Release

echo "==========================================="
echo "Build finished! Executable is located in build/Release/"
echo "Please make sure your ONNX model and IbInputSimulator.dll are in the same folder as the .exe"
pause
