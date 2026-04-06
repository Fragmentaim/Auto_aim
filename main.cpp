#include <iostream>
#include <string>
#include <stdexcept>
#include <windows.h>
#include <commdlg.h> // For GetOpenFileName

#include "Config.hpp"
#include "AimAssistant.hpp"

// --- Helper Functions ---
std::string OpenFileDialog() {
    OPENFILENAMEA ofn;
    CHAR szFile[260] = { 0 };
    ZeroMemory(&ofn, sizeof(OPENFILENAMEA));
    ofn.lStructSize = sizeof(OPENFILENAMEA);
    ofn.hwndOwner = NULL;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = "ONNX Models (*.onnx)\0*.onnx\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

    if (GetOpenFileNameA(&ofn) == TRUE) {
        return std::string(ofn.lpstrFile);
    }
    return "";
}

// --- 主函数 ---
int main(int argc, char* argv[]) {
    try {
        Config cfg;
        
        // 允许通过命令行参数或文件选择对话框指定模型
        if (argc > 1) {
            cfg.model_path = argv[1];
        } else {
            std::cout << "No model specified. Please select a YOLO ONNX model file." << std::endl;
            std::string selected_model = OpenFileDialog();
            if (!selected_model.empty()) {
                cfg.model_path = selected_model;
            } else {
                std::cout << "No model selected. Using default: " << cfg.model_path << std::endl;
            }
        }
        
        AimAssistant assistant(cfg);
        assistant.Run();
    }
    catch (const std::exception& e) {
        std::cerr << "\n\n[FATAL ERROR] An unrecoverable error occurred: " << e.what() << std::endl;
        std::cerr << "Please check the following:\n"
            << "1. The ONNX model file is in the correct directory.\n"
            << "2. Required DLLs (onnxruntime.dll, opencv_world*.dll, IbInputSimulator.dll) are present.\n"
            << "3. You have the correct NVIDIA drivers and CUDA/cuDNN installed for TensorRT support.\n"
            << "4. Run the program as an Administrator.\n\n"
            << "Press Enter to exit." << std::endl;
        std::cin.get();
        return -1;
    }
    std::cout << "\nProgram finished successfully." << std::endl;
    return 0;
}
