#ifdef SUR_PLATFORM_DESKTOP
#include <SurrealityCV/module/video/opencv_video_source.hpp>
#include <chrono>
#include <nlohmann/json.hpp>
#include <utility>

std::shared_ptr<scv::DataPacket> scv::video::OpenCVVideoSource::process(
    std::shared_ptr<scv::DataPacket> input) {
  if (input != nullptr) {
    throw std::runtime_error("Input to source module was not nullptr.");
  }
  // Create a shared pointer to a frame
  std::shared_ptr<scv::Frame> frame = std::make_shared<scv::Frame>();
  // Capture the image from the VideoCapture
  cv::Mat capture;
  cap_ >> capture;
  // If empty, errored at this part in the pipeline
  if (capture.empty()) return nullptr;

  // Check if we need to remap
  if (!rectificationMap1_.empty() || !rectificationMap2_.empty()) {
    cv::Mat undist;
    cv::remap(capture, undist, rectificationMap1_, rectificationMap2_, cv::INTER_LINEAR);
    frame->image = std::move(undist);
  } else {
    frame->image = std::move(capture);
  }

  frame->intrinsics = intrinsics_;
  frame->extrinsics = extrinsics_;
  const auto now = std::chrono::high_resolution_clock::now();
  const auto duration = now.time_since_epoch();
  const long long ms_ts = std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
  frame->timestamp = ms_ts;

  return frame;
}

scv::video::OpenCVVideoSource::OpenCVVideoSource(int camera_index,
                                                 cv::Mat intrinsics,
                                                 cv::Mat extrinsics)
    : intrinsics_(std::move(intrinsics)), extrinsics_(std::move(extrinsics)) {
  cap_.open(camera_index);
}

scv::video::OpenCVVideoSource::OpenCVVideoSource(int camera_index, cv::Mat intrinsics, cv::Mat extrinsics, cv::Mat distCoefs)
  : intrinsics_(std::move(intrinsics)), extrinsics_(std::move(extrinsics)), distCoeffs_(std::move(distCoefs)) {
  cap_.open(camera_index);
  if (!distCoeffs_.empty()) {
    // Get the frame size
    int frWidth = static_cast<int>(cap_.get(cv::CAP_PROP_FRAME_WIDTH));
    int frHeight = static_cast<int>(cap_.get(cv::CAP_PROP_FRAME_HEIGHT));
    cv::Size2i frSize(frWidth, frHeight);
    // Compute the new intrinsics
    cv::Mat kNew;
    cv::Rect roi;
    kNew = cv::getOptimalNewCameraMatrix(intrinsics_, distCoeffs_, frSize, 0.0, frSize, &roi);
    // Compute the rectification maps
    cv::Mat R = cv::Mat::eye(3, 3, CV_64F);
    cv::initUndistortRectifyMap(intrinsics_, distCoeffs_, R, kNew, frSize, CV_16SC2, rectificationMap1_, rectificationMap2_);
    // Write back the new camera matrix
    intrinsics_ = std::move(kNew);
  }
}

scv::video::OpenCVVideoSource::OpenCVVideoSource(int camera_index, cv::Mat intrinsics) : intrinsics_(std::move(intrinsics)) {
  extrinsics_ = cv::Mat::eye(4, 4, CV_32F);
  cap_.open(camera_index);
}

scv::video::OpenCVVideoSource::OpenCVVideoSource(
    const std::string& json_config) {
  auto parsed_config = nlohmann::json::parse(json_config);
  int camera_index = 0;
  if (parsed_config.contains("camera_index") &&
      parsed_config["camera_index"].is_number_integer()) {
    camera_index = parsed_config["camera_index"].get<int>();
  }
  bool valid_intrinsics = false;
  // Parse intrinsics
  if (parsed_config.contains("intrinsics") &&
      parsed_config["intrinsics"].is_array() &&
      parsed_config["intrinsics"].size() == 9) {
    // Assume valid
    valid_intrinsics = true;
    // Allocate the matrix
    intrinsics_ = cv::Mat(3, 3, CV_32F);
    // Iterate over rows
    for (int i = 0; i < 3; i++) {
      // Iterate columns within row
      for (int j = 0; j < 3; j++) {
        // Type check
        if (!parsed_config["intrinsics"][i * 3 + j].is_number()) {
          valid_intrinsics = false;
          break;
        }
        // assignment
        intrinsics_.at<float>(i, j) = parsed_config["intrinsics"][i * 3 + j].get<float>();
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
      parsed_config["extrinsics"].size() == 16) {
    // Assume valid extrinsics
    valid_extrinsics = true;
    // Allocate
    extrinsics_ = cv::Mat(4, 4, CV_32F);

    for (int i = 0; i < 4; i++) {
      for (int j = 0; j < 4; j++) {
        if (!parsed_config["extrinsics"][i * 4 + j].is_number()) {
          valid_extrinsics = false;
          break;
        }

        extrinsics_.at<float>(i, j) = parsed_config["extrinsics"][i * 4 + j].get<float>();
      }

      if (!valid_extrinsics) break;
    }
  }
  if (!valid_extrinsics) {
    extrinsics_ = cv::Mat::eye(cv::Size2i(4, 4), CV_32F);
  }

  cap_.open(camera_index);


  // Check if we need to parse distortion coefficients
  if (parsed_config.contains("dist_coeffs") && parsed_config["dist_coeffs"].is_array()) {
    int nCoefs = static_cast<int>(parsed_config["dist_coeffs"].size());
    // TODO: Maybe check coef size?
    cv::Mat distCoeffs(1, nCoefs, CV_32F);
    bool valid_dist_coefs = true;
    // Set things up for fast copy
    auto coefPtr = distCoeffs.ptr<float>(0);
    // Perform the copy of distortion coefficients
    for (int i = 0; i < nCoefs; i++) {
      if (!parsed_config["dist_coeffs"][i].is_number()) {
        valid_dist_coefs = false;
        break;
      }
      coefPtr[i] = parsed_config["dist_coeffs"][i].get<float>();
    }
    if (valid_dist_coefs) {
      distCoeffs_ = std::move(distCoeffs);
      if (!distCoeffs_.empty()) {
        // Get the frame size
        int frWidth = static_cast<int>(cap_.get(cv::CAP_PROP_FRAME_WIDTH));
        int frHeight = static_cast<int>(cap_.get(cv::CAP_PROP_FRAME_HEIGHT));
        cv::Size2i frSize(frWidth, frHeight);
        // Compute the new intrinsics
        cv::Mat kNew;
        cv::Rect roi;
        kNew = cv::getOptimalNewCameraMatrix(intrinsics_, distCoeffs_, frSize, 0.0, frSize, &roi);
        // Compute the rectification maps
        cv::Mat R = cv::Mat::eye(3, 3, CV_64F);
        cv::initUndistortRectifyMap(intrinsics_, distCoeffs_, R, kNew, frSize, CV_16SC2, rectificationMap1_, rectificationMap2_);
        // Write back the new camera matrix
        intrinsics_ = std::move(kNew);
      }
    }
  }
}

#endif