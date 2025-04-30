#include <SurrealityCV/module/video/opencv_video_source.hpp>

std::shared_ptr<scv::DataPacket> scv::video::OpenCVVideoSource::process(std::shared_ptr<scv::DataPacket> input) {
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
  frame->timestamp = std::time(nullptr);

  return frame;
}

scv::video::OpenCVVideoSource::OpenCVVideoSource(int camera_index,
                                                 cv::Mat intrinsics,
                                                 cv::Mat extrinsics)
    : intrinsics_(intrinsics), extrinsics_(extrinsics) {
  cap_.open(camera_index);
}
