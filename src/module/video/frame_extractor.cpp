#include <SurrealityCV/module/video/frame_extractor.hpp>

std::shared_ptr<scv::DataPacket> scv::video::FrameExtractorPoints2D::process(
    std::shared_ptr<scv::DataPacket> input) {
  const auto p2d = std::dynamic_pointer_cast<scv::Points2D>(input);
  if (!p2d) return nullptr;
  return p2d->source_frame;
}
std::shared_ptr<scv::DataPacket> scv::video::FrameExtractorPoints3D::process(
    std::shared_ptr<scv::DataPacket> input) {
  const auto p3d = std::dynamic_pointer_cast<scv::Points3D>(input);
  if (!p3d) return nullptr;
  return p3d->source_frame;
}

std::shared_ptr<scv::DataPacket> scv::video::FrameExtractorPoses3D::process(
  std::shared_ptr<scv::DataPacket> input) {
    const auto p3d = std::dynamic_pointer_cast<scv::Poses3D>(input);
    if (!p3d) return nullptr;
    return p3d->source_frame;
}