#include "AimAssistant.hpp"
#include <iostream>
#include <chrono>
#include <thread>
#include <random>
#include <iomanip>

#define CVUI_IMPLEMENTATION
#include "cvui.h"

AimAssistant::AimAssistant(const Config& user_cfg)
    : cfg(user_cfg),
    capturer(cfg.crop_size, cfg.crop_size), // 传递 crop_size
    detector(cfg),
    mouse(),
    crop_region((capturer.getWidth() - cfg.crop_size) / 2, (capturer.getHeight() - cfg.crop_size) / 2, cfg.crop_size, cfg.crop_size),
    crop_center(cfg.crop_size / 2, cfg.crop_size / 2),
    is_visualizing(cfg.enable_visualization)
{
    if (capturer.getWidth() < cfg.crop_size || capturer.getHeight() < cfg.crop_size) {
        throw std::runtime_error("Screen resolution is smaller than configured crop_size.");
    }
    mouse_correction_factor_h = (cfg.horizontal_fov / static_cast<double>(capturer.getWidth()))
        * (cfg.pixels_for_360_turn / 360.0);
    mouse_correction_factor_v = (cfg.vertical_fov / static_cast<double>(capturer.getHeight()))
        * (cfg.pixels_for_360_turn / 360.0);
    if (is_visualizing) {
        cv::namedWindow(cfg.window_name, cv::WINDOW_AUTOSIZE);
        cvui::init(cfg.window_name);
    }
    std::cout << "--- Detection will run on a centered " << cfg.crop_size << "x" << cfg.crop_size << " region. ---" << std::endl;
    print_instructions();
}

AimAssistant::~AimAssistant() {
    if (is_visualizing) cv::destroyAllWindows();
}

void AimAssistant::Run() {
    while (true) {
        auto loop_start_time = std::chrono::high_resolution_clock::now();
        if (!capturer.CaptureFrame(captured_frame, crop_region)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            continue;
        }
        detector.Detect(captured_frame, detections, cfg, timings);
        Detection* best_target = findBestTarget();
        
        // Update correction factors dynamically
        mouse_correction_factor_h = (cfg.horizontal_fov / static_cast<double>(capturer.getWidth())) * (cfg.pixels_for_360_turn / 360.0);
        mouse_correction_factor_v = (cfg.vertical_fov / static_cast<double>(capturer.getHeight())) * (cfg.pixels_for_360_turn / 360.0);
        
        handleMouseInput(best_target);
        auto loop_end_time = std::chrono::high_resolution_clock::now();
        timings.total_loop_ms = std::chrono::duration<double, std::milli>(loop_end_time - loop_start_time).count();
        updateAndPrintStats();
        if (is_visualizing) {
            handleVisualization(best_target);
        }
        char key = static_cast<char>(cv::waitKey(1));
        if (key == 27) { // ESC
            std::cout << "\nESC pressed. Exiting..." << std::endl;
            break;
        }
        if (key == 'v' || key == 'V') {
            toggleVisualization();
        }
    }
}

void AimAssistant::print_instructions() {
    std::cout << "\n--- Controls ---" << std::endl;
    std::cout << "    [Hold Left Mouse Button] to smoothly lock onto a target." << std::endl;
    std::cout << "    [Press F8] to move mouse to target ONCE (for accuracy test)." << std::endl;
    std::cout << "    [Press V in visualization window] to toggle visualization ON/OFF." << std::endl;
    std::cout << "    [Press ESC in visualization window] to quit." << std::endl;
}

Detection* AimAssistant::findBestTarget() {
    Detection* target = nullptr;
    double min_dist_to_center = cfg.max_lock_distance_pixels;
    for (auto& det : detections) {
        cv::Point box_center(det.box.x + det.box.width / 2, det.box.y + det.box.height / 2);
        double dist = std::hypot(box_center.x - crop_center.x, box_center.y - crop_center.y);
        if (dist < min_dist_to_center) {
            min_dist_to_center = dist;
            target = &det;
        }
    }
    return target;
}

void AimAssistant::handleMouseInput(const Detection* target) {
    if (!target) return;
    if (GetAsyncKeyState(cfg.smooth_aim_key) & 0x8000) {
        cv::Point target_point(
            target->box.x + target->box.width / 2,
            target->box.y + static_cast<int>(target->box.height * cfg.target_y_ratio)
        );
        double dx_pixels = target_point.x - crop_center.x;
        double dy_pixels = target_point.y - crop_center.y;
        double corrected_dx = dx_pixels * mouse_correction_factor_h;
        double corrected_dy = dy_pixels * mouse_correction_factor_v;
        
        // Add some human-like random jitter
        static std::mt19937 rng(std::random_device{}());
        std::uniform_int_distribution<int> dist(-cfg.mouse_random_jitter, cfg.mouse_random_jitter);
        
        int move_x = static_cast<int>(corrected_dx * cfg.aim_smoothing_x) + (std::abs(corrected_dx) > 2 ? dist(rng) : 0);
        int move_y = static_cast<int>(corrected_dy * cfg.aim_smoothing_y) + (std::abs(corrected_dy) > 2 ? dist(rng) : 0);
        
        if (std::abs(move_x) > 0 || std::abs(move_y) > 0) {
            mouse.MoveRelative(move_x, move_y);
        }
    }
    static bool f8_was_pressed = false;
    bool f8_is_pressed = GetAsyncKeyState(cfg.single_shot_key) & 0x8000;
    if (f8_is_pressed && !f8_was_pressed) {
        cv::Point target_point(
            target->box.x + target->box.width / 2,
            target->box.y + static_cast<int>(target->box.height * cfg.target_y_ratio)
        );
        double dx_pixels = target_point.x - crop_center.x;
        double dy_pixels = target_point.y - crop_center.y;
        double corrected_dx = dx_pixels * mouse_correction_factor_h;
        double corrected_dy = dy_pixels * mouse_correction_factor_v;
        int move_x = static_cast<int>(corrected_dx);
        int move_y = static_cast<int>(corrected_dy);
        if (std::abs(move_x) > 0 || std::abs(move_y) > 0) {
            mouse.MoveRelative(move_x, move_y);
        }
    }
    f8_was_pressed = f8_is_pressed;
}

void AimAssistant::updateAndPrintStats() {
    const double smoothing_factor = 0.05;
    if (is_first_frame) {
        smoothed_total = timings.total_loop_ms;
        smoothed_pre = timings.preprocess_ms;
        smoothed_inf = timings.inference_ms;
        smoothed_post = timings.postprocess_ms;
        is_first_frame = false;
    }
    else {
        smoothed_total = smoothing_factor * timings.total_loop_ms + (1.0 - smoothing_factor) * smoothed_total;
        smoothed_pre = smoothing_factor * timings.preprocess_ms + (1.0 - smoothing_factor) * smoothed_pre;
        smoothed_inf = smoothing_factor * timings.inference_ms + (1.0 - smoothing_factor) * smoothed_inf;
        smoothed_post = smoothing_factor * timings.postprocess_ms + (1.0 - smoothing_factor) * smoothed_post;
    }
    if (++frame_count_for_console % 30 == 0 && smoothed_total > 0) {
        double smoothed_fps = 1000.0 / smoothed_total;
        std::cout << std::fixed << std::setprecision(1)
            << "\r[LIVE] FPS: " << std::setw(5) << smoothed_fps
            << " | Total Delay: " << std::setw(5) << smoothed_total << "ms"
            << " (Pre: " << smoothed_pre << ", Inf: " << smoothed_inf << ", Post: " << smoothed_post << ")"
            << "        " << std::flush;
    }
}

void AimAssistant::handleVisualization(const Detection* best_target) {
    cv::circle(captured_frame, crop_center, static_cast<int>(cfg.max_lock_distance_pixels), cv::Scalar(255, 255, 0), 1);
    for (const auto& det : detections) {
        cv::Scalar color = (&det == best_target) ? cv::Scalar(0, 0, 255) : cv::Scalar(0, 255, 0);
        cv::rectangle(captured_frame, det.box, color, 2);
        std::string label = "ID:" + std::to_string(det.class_id) + " " + cv::format("%.2f", det.confidence);
        cv::putText(captured_frame, label, cv::Point(det.box.x, det.box.y - 5), cv::FONT_HERSHEY_SIMPLEX, 0.5, color, 1);
    }
    
    cvui::context(cfg.window_name);
    cvui::window(captured_frame, 10, 10, 250, 520, "Aim Assistant Settings");
    cvui::beginColumn(captured_frame, 20, 40, 230, 470, 10);
    
    cvui::text("Aim Speed X");
    cvui::trackbar(210, &cfg.aim_smoothing_x, 0.0, 2.0);

    cvui::text("Aim Speed Y");
    cvui::trackbar(210, &cfg.aim_smoothing_y, 0.0, 2.0);
    
    cvui::text("Confidence Thresh");
    cvui::trackbar(210, &cfg.confidence_threshold, 0.01f, 1.0f);
    
    cvui::text("Max Lock Dist");
    cvui::trackbar(210, &cfg.max_lock_distance_pixels, 10, 300);
    
    cvui::text("Target Y Ratio");
    cvui::trackbar(210, &cfg.target_y_ratio, 0.0, 1.0);

    cvui::text("Horizontal FOV");
    cvui::trackbar(210, &cfg.horizontal_fov, 60.0, 140.0);
    
    cvui::text("Vertical FOV");
    cvui::trackbar(210, &cfg.vertical_fov, 60.0, 140.0);

    cvui::text("Mouse Jitter");
    cvui::trackbar(210, &cfg.mouse_random_jitter, 0, 10);
    
    cvui::endColumn();
    
    cvui::update();

    if (smoothed_total > 0) {
        double smoothed_fps = 1000.0 / smoothed_total;
        std::ostringstream stats_stream;
        stats_stream << std::fixed << std::setprecision(1) << "FPS: " << smoothed_fps;
        cv::putText(captured_frame, stats_stream.str(), cv::Point(280, 30), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 255), 2);
    }
    cv::imshow(cfg.window_name, captured_frame);
}

void AimAssistant::toggleVisualization() {
    is_visualizing = !is_visualizing;
    if (is_visualizing) {
        cv::namedWindow(cfg.window_name, cv::WINDOW_AUTOSIZE);
        cvui::init(cfg.window_name);
        std::cout << "\n[INFO] Visualization toggled ON." << std::endl;
    }
    else {
        cv::destroyAllWindows();
        std::cout << "\n[INFO] Visualization toggled OFF. Console stats will continue." << std::endl;
    }
}
