#pragma once

#include <string>
#include <windows.h> // For VK_LBUTTON, VK_F8

// --- 1. 配置中心 (Config) ---
class Config {
public:
    std::string model_path = "apex_final.onnx";
    bool use_end_to_end_onnx = true;
    std::string trt_cache_path = ".\\engine_cache";
    int crop_size = 640;
    int max_lock_distance_pixels = 100;
    float confidence_threshold = 0.5f;
    float nms_threshold = 0.4f;
    int smooth_aim_key = VK_LBUTTON;
    int single_shot_key = VK_F8;
    double aim_smoothing_x = 1.0;
    double aim_smoothing_y = 1.0;
    double target_y_ratio = 0.3;
    double sensitivity = 1.0;
    double pixels_for_360_turn = 16410;
    double horizontal_fov = 120.0;
    double vertical_fov = 90.0;
    bool enable_visualization = true;
    std::string window_name = "YOLO Real-time Detection";
    bool use_openvino = false;
    bool use_tensorrt = true;
    int mouse_random_jitter = 3;
};
