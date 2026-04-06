#pragma once

#include <vector>
#include <opencv2/opencv.hpp>
#include "Config.hpp"
#include "Types.hpp"
#include "ScreenCapturer.hpp"
#include "ObjectDetector.hpp"
#include "MouseController.hpp"

// --- 5. 核心协调器 (AimAssistant) ---
class AimAssistant {
public:
    AimAssistant(const Config& user_cfg);
    ~AimAssistant();

    void Run();

private:
    void print_instructions();
    Detection* findBestTarget();
    void handleMouseInput(const Detection* target);
    void updateAndPrintStats();
    void handleVisualization(const Detection* best_target);
    void toggleVisualization();

    Config cfg;
    ScreenCapturer capturer;
    ObjectDetector detector;
    MouseController mouse;
    const cv::Rect crop_region;
    const cv::Point crop_center;
    double mouse_correction_factor_h = 1.0;
    double mouse_correction_factor_v = 1.0;
    cv::Mat captured_frame;
    std::vector<Detection> detections;
    TimingDetails timings;
    bool is_visualizing;
    double smoothed_total = 0.0, smoothed_pre = 0.0, smoothed_inf = 0.0, smoothed_post = 0.0;
    bool is_first_frame = true;
    int frame_count_for_console = 0;
};
