#ifdef SUR_PLATFORM_DESKTOP
#include <SurrealityCV/module/video/opencv_video_source.hpp>
#include <chrono>
#include <nlohmann/json.hpp>

std::shared_ptr<scv::DataPacket> scv::video::OpenCVVideoSource::process(
    std::shared_ptr<scv::DataPacket> input) {
  if (input != nullptr) {
    throw std::runtime_error("Input to source module was not nullptr.");
  }
  // Create a shared pointer to a frame
  std::shared_ptr<scv::Frame> frame = std::make_shared<scv::Frame>();
  // Capture the image from the VideoCapture
  cap_ >> frame->image;
  // If empty, errored at this part in the pipeline
  if (frame->image.empty()) return 0;

  frame->intrinsics = intrinsics_;
  frame->extrinsics = extrinsics_;
  auto now = std::chrono::high_resolution_clock::now();
  auto duration = now.time_since_epoch();
  long long ms_ts = std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
  frame->timestamp = ms_ts;

  return frame;
}

scv::video::OpenCVVideoSource::OpenCVVideoSource(int camera_index,
                                                 cv::Mat intrinsics,
                                                 cv::Mat extrinsics)
    : intrinsics_(intrinsics), extrinsics_(extrinsics) {
  cap_.open(camera_index);
}

scv::video::OpenCVVideoSource::OpenCVVideoSource(
    const std::string& json_config) {
  auto parsed_config = nlohmann::json::parse(json_config);
  int camera_index = 0;
  if (parsed_config.contains("camera_index") &&
      parsed_config["camera_index"].is_number_integer()) {
    camera_index = parsed_config["camera_index"];
  }
  bool valid_intrinsics = false;
  // Parse intrinsics
  if (parsed_config.contains("intrinsics") &&
      parsed_config["intrinsics"].is_array() &&
      parsed_config["intrinsics"].size() == 3) {
    // Assume valid
    valid_intrinsics = true;
    // Allocate the matrix
    intrinsics_ = cv::Mat(3, 3, CV_32F);
    for (int i = 0; i < 3; i++) {
      // Get this row
      nlohmann::json row = parsed_config["intrinsics"][i];

      // Make sure this is a 3 vector
      if (!row.is_array() || row.size() != 3) {
        valid_intrinsics = false;
        break;
      }

      // Iterate row
      for (int j = 0; j < 3; j++) {
        // Type check
        if (!row[j].is_number()) {
          valid_intrinsics = false;
          break;
        }
        // assignment
        intrinsics_.at<float>(i, j) = row[j].get<float>();
      }

      if (!valid_intrinsics) break;
    }
  }
  if (!valid_intrinsics) {
    // Default to eye
    intrinsics_ = cv::Mat::eye(cv::Size2i(3, 3), CV_32F);
  }
  // Parse extrinsics
  bool valid_extrinsics = false;
  if (parsed_config.contains("extrinsics") &&
      parsed_config["extrinsics"].is_array() &&
      parsed_config["extrinsics"].size() == 4) {
    // Assume valid extrinsics
    valid_extrinsics = true;
    // Allocate
    extrinsics_ = cv::Mat(4, 4, CV_32F);

    for (int i = 0; i < 4; i++) {
      nlohmann::json row = parsed_config["extrinsics"][i];

      if (!row.is_array() || row.size() != 4) {
        valid_extrinsics = false;
        break;
      }

      for (int j = 0; j < 4; j++) {
        if (!row[j].is_number()) {
          valid_extrinsics = false;
          break;
        }

        extrinsics_.at<float>(i, j) = row[j].get<float>();
      }

      if (!valid_extrinsics) break;
    }
  }
  if (!valid_extrinsics) {
    extrinsics_ = cv::Mat::eye(cv::Size2i(4, 4), CV_32F);
  }

  std::cout << intrinsics_ << std::endl;
  cap_.open(camera_index);
}

#endif