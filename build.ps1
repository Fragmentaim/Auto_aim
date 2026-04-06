param (
    [string]$Architecture = "x64",
    [string]$Configuration = "Release"
)

# 1. Download OpenCV 4.11.0 prebuilt Windows binaries (if not exists)
$opencv_zip = "opencv-4.11.0-windows.exe"
$opencv_url = "https://github.com/opencv/opencv/releases/download/4.11.0/opencv-4.11.0-windows.exe"
if (-not (Test-Path "opencv")) {
    Write-Host "Downloading OpenCV 4.11.0..."
    Invoke-WebRequest -Uri $opencv_url -OutFile $opencv_zip
    Write-Host "Extracting OpenCV..."
    # The exe is a self-extracting zip
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    Start-Process -FilePath $opencv_zip -ArgumentList "-o`"opencv`" -y" -Wait -NoNewWindow
}

# 2. Download ONNXRuntime 1.16.3 with TensorRT and OpenVINO support
$ort_zip = "onnxruntime-win-x64-gpu-1.16.3.zip"
$ort_url = "https://github.com/microsoft/onnxruntime/releases/download/v1.16.3/onnxruntime-win-x64-gpu-1.16.3.zip"
if (-not (Test-Path "onnxruntime")) {
    Write-Host "Downloading ONNXRuntime 1.16.3..."
    Invoke-WebRequest -Uri $ort_url -OutFile $ort_zip
    Write-Host "Extracting ONNXRuntime..."
    Expand-Archive -Path $ort_zip -DestinationPath "onnxruntime"
    Move-Item -Path "onnxruntime\onnxruntime-win-x64-gpu-1.16.3\*" -Destination "onnxruntime\"
}

# 3. Setup MSVC environment
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) {
    Write-Host "ERROR: vswhere.exe not found! Please install Visual Studio 2019/2022 with C++ desktop development."
    exit 1
}

$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) {
    Write-Host "ERROR: Visual Studio with C++ tools not found!"
    exit 1
}

$vcvars = "$vsPath\VC\Auxiliary\Build\vcvarsall.bat"
if (-not (Test-Path $vcvars)) {
    Write-Host "ERROR: vcvarsall.bat not found at $vcvars"
    exit 1
}

Write-Host "Setting up MSVC environment..."
cmd.exe /c "`"$vcvars`" $Architecture && set" | ForEach-Object {
    if ($_ -match "^(.*?)=(.*)$") {
        Set-Item -Path "Env:\$($matches[1])" -Value $matches[2]
    }
}

# 4. Compile main.cpp and all other source files
Write-Host "Compiling source files..."
$include_dirs = "/I.\opencv\opencv\build\include /I.\onnxruntime\include"
$lib_dirs = "/link /LIBPATH:.\opencv\opencv\build\x64\vc16\lib /LIBPATH:.\onnxruntime\lib"

# Notice: #pragma comment(lib, "opencv_world4110.lib") is in main.cpp, which requires OpenCV 4.11.0
cl.exe /O2 /EHsc /std:c++17 main.cpp MouseController.cpp ScreenCapturer.cpp ObjectDetector.cpp AimAssistant.cpp $include_dirs $lib_dirs d3d11.lib dxgi.lib user32.lib gdi32.lib comdlg32.lib /out:YoloAimAssistant.exe

if ($LASTEXITCODE -eq 0) {
    Write-Host "Build successful! Copying DLLs..."
    Copy-Item ".\opencv\opencv\build\x64\vc16\bin\opencv_world4110.dll" -Destination "." -Force
    Copy-Item ".\onnxruntime\lib\onnxruntime.dll" -Destination "." -Force
    Copy-Item ".\onnxruntime\lib\onnxruntime_providers_shared.dll" -Destination "." -Force
    Copy-Item ".\onnxruntime\lib\onnxruntime_providers_cuda.dll" -Destination "." -Force
    Copy-Item ".\onnxruntime\lib\onnxruntime_providers_tensorrt.dll" -Destination "." -Force
    Write-Host "Done. You can now run YoloAimAssistant.exe"
} else {
    Write-Host "Build failed."
}
