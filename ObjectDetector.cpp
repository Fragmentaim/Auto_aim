#include "ObjectDetector.hpp"
#include <iostream>
#include <chrono>

#pragma comment(lib, "onnxruntime.lib")

ObjectDetector::ObjectDetector(const Config& cfg)
    : env(ORT_LOGGING_LEVEL_WARNING, "Realtime_YOLO_Detector"), session(nullptr) {

    std::cout << "--- Initializing ONNX Runtime and YOLO model... ---" << std::endl;
    Ort::SessionOptions session_options;
    session_options.SetIntraOpNumThreads(1);
    session_options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);

    if (cfg.use_openvino) {
        try {
            OrtOpenVINOProviderOptions ov_options;
            ov_options.device_type = "GPU"; // Enable Intel GPU XMX
            session_options.AppendExecutionProvider_OpenVINO(ov_options);
            std::cout << "--- OpenVINO Execution Provider (GPU) enabled! ---" << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Failed to enable OpenVINO EP: " << e.what() << "\nFalling back to CPU." << std::endl;
        }
    } else if (cfg.use_tensorrt) {
        try {
            OrtTensorRTProviderOptions trt_options{};
            trt_options.device_id = 0;
            trt_options.trt_fp16_enable = 1;
            trt_options.trt_engine_cache_enable = 1;
            trt_options.trt_engine_cache_path = cfg.trt_cache_path.c_str();
            session_options.AppendExecutionProvider_TensorRT(trt_options);
            std::cout << "--- TensorRT Execution Provider enabled! ---" << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Failed to enable TensorRT EP: " << e.what() << "\nFalling back to CPU." << std::endl;
        }
    }

    std::wstring w_model_path(cfg.model_path.begin(), cfg.model_path.end());
    session = Ort::Session(env, w_model_path.c_str(), session_options);
    
    Ort::AllocatorWithDefaultOptions allocator;
    input_name = session.GetInputNameAllocated(0, allocator).get();
    output_name = session.GetOutputNameAllocated(0, allocator).get();
    input_names = { input_name.c_str() };
    output_names = { output_name.c_str() };

    std::cout << "--- Model loaded successfully! ---" << std::endl;
}

void ObjectDetector::Detect(const cv::Mat& image, std::vector<Detection>& detections, const Config& cfg, TimingDetails& timings) {
    detections.clear();
    auto stage_start = std::chrono::high_resolution_clock::now();

    auto input_tensor_info = session.GetInputTypeInfo(0).GetTensorTypeAndShapeInfo();
    auto input_shape = input_tensor_info.GetShape();
    int64_t input_height = input_shape[2];
    int64_t input_width = input_shape[3];

    if (input_height <= 0) input_height = cfg.crop_size;
    if (input_width <= 0) input_width = cfg.crop_size;
    
    std::vector<int64_t> actual_input_shape = input_shape;
    actual_input_shape[0] = 1;
    actual_input_shape[2] = input_height;
    actual_input_shape[3] = input_width;

    float ratio_h = static_cast<float>(input_height) / image.rows;
    float ratio_w = static_cast<float>(input_width) / image.cols;
    float ratio = std::min(ratio_h, ratio_w);
    int new_w = static_cast<int>(image.cols * ratio);
    int new_h = static_cast<int>(image.rows * ratio);

    cv::Mat resized_img;
    cv::resize(image, resized_img, cv::Size(new_w, new_h));

    cv::Mat canvas = cv::Mat::ones(cv::Size(static_cast<int>(input_width), static_cast<int>(input_height)), CV_8UC3) * 114;
    int paste_x = (static_cast<int>(input_width) - new_w) / 2;
    int paste_y = (static_cast<int>(input_height) - new_h) / 2;
    resized_img.copyTo(canvas(cv::Rect(paste_x, paste_y, new_w, new_h)));

    cv::Mat blob = cv::dnn::blobFromImage(canvas, 1.0 / 255.0, cv::Size(input_width, input_height), cv::Scalar(), true, false);

    auto stage_end_preprocess = std::chrono::high_resolution_clock::now();
    timings.preprocess_ms = std::chrono::duration_cast<std::chrono::microseconds>(stage_end_preprocess - stage_start).count() / 1000.0;

    Ort::MemoryInfo memory_info = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
    Ort::Value input_tensor = Ort::Value::CreateTensor<float>(memory_info, blob.ptr<float>(), blob.total(), actual_input_shape.data(), actual_input_shape.size());

    auto output_tensors = session.Run(Ort::RunOptions{ nullptr }, input_names.data(), &input_tensor, 1, output_names.data(), 1);
    auto stage_end_inference = std::chrono::high_resolution_clock::now();
    timings.inference_ms = std::chrono::duration_cast<std::chrono::microseconds>(stage_end_inference - stage_end_preprocess).count() / 1000.0;

    if (cfg.use_end_to_end_onnx) {
        const float* output_data = output_tensors.front().GetTensorData<float>();
        const auto& output_shape = output_tensors.front().GetTensorTypeAndShapeInfo().GetShape();
        const int num_detections = static_cast<int>(output_shape[1]);

        for (int i = 0; i < num_detections; ++i) {
            const float confidence = output_data[i * 6 + 4];
            if (confidence >= cfg.confidence_threshold) {
                const float x1 = output_data[i * 6 + 0];
                const float y1 = output_data[i * 6 + 1];
                const float x2 = output_data[i * 6 + 2];
                const float y2 = output_data[i * 6 + 3];
                const int class_id = static_cast<int>(output_data[i * 6 + 5]);
                int left = static_cast<int>((x1 - paste_x) / ratio);
                int top = static_cast<int>((y1 - paste_y) / ratio);
                int width = static_cast<int>((x2 - x1) / ratio);
                int height = static_cast<int>((y2 - y1) / ratio);
                detections.emplace_back(Detection{ cv::Rect(left, top, width, height), confidence, class_id });
            }
        }
    }
    else {
        const float* output_data = output_tensors.front().GetTensorData<float>();
        const auto& output_shape = output_tensors.front().GetTensorTypeAndShapeInfo().GetShape();
        
        bool is_yolov8 = output_shape[1] < output_shape[2];
        cv::Mat output_mat;
        if (is_yolov8) {
            output_mat = cv::Mat(output_shape[1], output_shape[2], CV_32F, (void*)output_data);
            output_mat = output_mat.t();
        } else {
            output_mat = cv::Mat(output_shape[1], output_shape[2], CV_32F, (void*)output_data);
        }

        std::vector<cv::Rect> boxes;
        std::vector<float> confidences;
        std::vector<int> class_ids;
        for (int i = 0; i < output_mat.rows; ++i) {
            cv::Mat classes_scores = output_mat.row(i).colRange(4, output_mat.cols);
            cv::Point class_id_point;
            double max_score;
            cv::minMaxLoc(classes_scores, 0, &max_score, 0, &class_id_point);
            if (max_score > cfg.confidence_threshold) {
                confidences.push_back(static_cast<float>(max_score));
                class_ids.push_back(class_id_point.x);
                float cx = output_mat.at<float>(i, 0);
                float cy = output_mat.at<float>(i, 1);
                float w = output_mat.at<float>(i, 2);
                float h = output_mat.at<float>(i, 3);
                int left = static_cast<int>((cx - 0.5f * w - paste_x) / ratio);
                int top = static_cast<int>((cy - 0.5f * h - paste_y) / ratio);
                int width = static_cast<int>(w / ratio);
                int height = static_cast<int>(h / ratio);
                boxes.emplace_back(left, top, width, height);
            }
        }
        std::vector<int> nms_indices;
        cv::dnn::NMSBoxes(boxes, confidences, cfg.confidence_threshold, cfg.nms_threshold, nms_indices);
        for (int idx : nms_indices) {
            detections.emplace_back(Detection{ boxes[idx], confidences[idx], class_ids[idx] });
        }
    }
    auto stage_end_postprocess = std::chrono::high_resolution_clock::now();
    timings.postprocess_ms = std::chrono::duration_cast<std::chrono::microseconds>(stage_end_postprocess - stage_end_inference).count() / 1000.0;
}
