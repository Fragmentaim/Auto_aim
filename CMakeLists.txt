cmake_minimum_required(VERSION 3.15)
project(YoloAimAssistant)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Check if VCPKG is used
find_package(OpenCV REQUIRED)
find_package(onnxruntime REQUIRED)

add_executable(YoloAimAssistant 
    main.cpp
    MouseController.cpp
    ScreenCapturer.cpp
    ObjectDetector.cpp
    AimAssistant.cpp
)

# Link D3D11 and DXGI
target_link_libraries(YoloAimAssistant PRIVATE d3d11 dxgi)

# Link OpenCV
target_link_libraries(YoloAimAssistant PRIVATE ${OpenCV_LIBS})

# Link ONNXRuntime
target_link_libraries(YoloAimAssistant PRIVATE onnxruntime)

# Copy required DLLs to the output directory
add_custom_command(TARGET YoloAimAssistant POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_SOURCE_DIR}/IbInputSimulator.dll"
    $<TARGET_FILE_DIR:YoloAimAssistant>
)
