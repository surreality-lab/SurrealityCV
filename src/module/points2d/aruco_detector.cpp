#include <nlohmann/json.hpp>
#include <SurrealityCV/module/points2d/aruco_detector.hpp>

scv::points2d::ArucoDetector::ArucoDetector(const std::string& json_config) {
  // Parse the config
  // TODO: Add more options here
  auto parsed_config = nlohmann::json::parse(json_config);
  int dict_type = 0;
  if (parsed_config.contains("dictionary_type") && parsed_config["dictionary_type"].is_number_integer()) {
    dict_type = parsed_config["dictionary_type"].get<int>();
  }
  dictionary_ = cv::aruco::getPredefinedDictionary(dict_type);
  detector_params_ = cv::aruco::DetectorParameters();
  detector_ = cv::aruco::ArucoDetector(dictionary_, detector_params_);
}

scv::points2d::ArucoDetector::ArucoDetector(cv::aruco::ArucoDetector detector)
    : detector_(detector) {
  dictionary_ = detector_.getDictionary();
  detector_params_ = detector_.getDetectorParameters();
}

scv::points2d::ArucoDetector::ArucoDetector(
    cv::aruco::DetectorParameters detector_params,
    cv::aruco::Dictionary dictionary)
    : detector_params_(detector_params), dictionary_(dictionary) {
  detector_ = cv::aruco::ArucoDetector(dictionary_, detector_params_);
}

scv::points2d::ArucoDetector::ArucoDetector(
    cv::aruco::PredefinedDictionaryType dictionary_type) {
  dictionary_ = cv::aruco::getPredefinedDictionary(dictionary_type);
  detector_params_ = cv::aruco::DetectorParameters();
  detector_ = cv::aruco::ArucoDetector(dictionary_, detector_params_);
}

std::shared_ptr<scv::DataPacket> scv::points2d::ArucoDetector::process(
    std::shared_ptr<scv::DataPacket> input) {
  // Cast the input to a frame
  auto frame = std::dynamic_pointer_cast<Frame>(input);
  if (!frame) return nullptr;
  // Detect markers
  std::vector<int> markerIds;
  std::vector<std::vector<cv::Point2f>> markerCorners;
  detector_.detectMarkers(frame->image, markerCorners, markerIds);
  // Allocate the Points2D
  std::shared_ptr<scv::Points2D> p2d = std::make_shared<scv::Points2D>();
  // Flatten the corners
  p2d->points = std::vector<cv::Point2f>();
  p2d->points.reserve(markerIds.size() * 4);
  for (int i = 0; i < markerIds.size(); i++) {
    p2d->points.push_back(markerCorners[i][0]);
    p2d->points.push_back(markerCorners[i][1]);
    p2d->points.push_back(markerCorners[i][2]);
    p2d->points.push_back(markerCorners[i][3]);
  }
  // Multiply each marker id by 4
  p2d->labels = std::vector<int>();
  p2d->labels.reserve(markerIds.size() * 4);
  for (int i = 0; i < markerIds.size(); i++) {
    p2d->labels.push_back(markerIds[i] * 4);
    p2d->labels.push_back(markerIds[i] * 4 + 1);
    p2d->labels.push_back(markerIds[i] * 4 + 2);
    p2d->labels.push_back(markerIds[i] * 4 + 3);
  }
  p2d->source_frame = std::move(frame);
  // Call the next round of process
  return p2d;
}
