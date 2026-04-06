# Yolo Aim Assistant

A hardware-accelerated, highly-customizable YOLO-based AI Aim Assistant built in C++.

## Features Implemented
1. **YOLO Compatibility**: Auto-detects output shapes and dynamic sizes, making it compatible with **YOLOv5, YOLOv8, and YOLOv11** natively exported ONNX models.
2. **OpenVINO EP Support**: Added Intel GPU (XMX) acceleration through the OpenVINO execution provider alongside TensorRT.
3. **Human-like Mouse Movements**: Introduced randomness (jitter) into the mouse smoothing path to evade heuristic anti-cheat algorithms.
4. **FOV Calibration**: Implemented `horizontal_fov` and `vertical_fov` input settings to automatically calculate precise pixel-to-degree mappings across different games.
5. **Real-time UI**: Built a real-time UI overlay directly inside the OpenCV visualization window using `cvui`, allowing instantaneous configuration changes without restarting. Including separate sliders for X and Y aim speeds.
6. **Executable Compilation**: Set up a robust CMake build system paired with `vcpkg` dependency management.

## Compilation to `.exe`
The project is set up to automatically fetch dependencies and compile on Windows via `vcpkg`.

1. Open a PowerShell or CMD prompt as Administrator.
2. Run `build.bat`.
3. The script will install `opencv4` and `onnxruntime` (with TensorRT and OpenVINO) automatically via vcpkg.
4. The executable will be compiled to `build/Release/YoloAimAssistant.exe`.

> Make sure you place `IbInputSimulator.dll` and your ONNX models in the same directory as the compiled `.exe` before running.
