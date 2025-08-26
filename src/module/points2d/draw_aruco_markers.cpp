#include <SurrealityCV/module/points2d/draw_aruco_markers.hpp>

std::shared_ptr<scv::DataPacket> scv::points2d::DrawArucoMarkers::process(
    std::shared_ptr<scv::DataPacket> input) {
  auto p2d = std::dynamic_pointer_cast<scv::Points2D>(input);
  if (!p2d) return nullptr;
  // Create the new frame
  std::shared_ptr<scv::Points2D> new_frame = std::make_shared<scv::Points2D>();
  new_frame->source_frame = std::move(p2d->source_frame);
  // Reshape the input
  std::vector<int> markerIds;
  std::vector<std::vector<cv::Point2f>> markerCorners;
  markerIds.reserve(p2d->labels.size() / 4);
  markerCorners.reserve(p2d->labels.size() / 4);
  for (int i = 0; i < p2d->labels.size(); i += 4) {
    markerIds.push_back(p2d->labels[i] / 4);
    markerCorners.push_back(std::vector<cv::Point2f>());
    markerCorners[i / 4].push_back(p2d->points[i]);
    markerCorners[i / 4].push_back(p2d->points[i + 1]);
    markerCorners[i / 4].push_back(p2d->points[i + 2]);
    markerCorners[i / 4].push_back(p2d->points[i + 3]);
  }
  new_frame->labels = std::move(p2d->labels);
  new_frame->points = std::move(p2d->points);
  // Run draw
  if (markerIds.size() > 0) {
    cv::aruco::drawDetectedMarkers(new_frame->source_frame->image,
                                   markerCorners, markerIds);
  }
  // Pass it on
  return new_frame;
}