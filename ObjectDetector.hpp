#pragma once

#include <vector>
#include <opencv2/opencv.hpp>
#include <onnxruntime_cxx_api.h>
#include "Types.hpp"
#include "Config.hpp"

// --- 4. 目标检测器 (ObjectDetector) ---
class ObjectDetector {
public:
    ObjectDetector(const Config& cfg);

    ObjectDetector(const ObjectDetector&) = delete;
    ObjectDetector& operator=(const ObjectDetector&) = delete;

    void Detect(const cv::Mat& image, std::vector<Detection>& detections, const Config& cfg, TimingDetails& timings);

private:
    Ort::Env env;
    Ort::Session session;
    
    // Cached input/output names to avoid allocating every frame
    std::string input_name;
    std::string output_name;
    std::vector<const char*> input_names;
    std::vector<const char*> output_names;
};
