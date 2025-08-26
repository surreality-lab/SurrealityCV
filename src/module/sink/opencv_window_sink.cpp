#ifdef SUR_PLATFORM_DESKTOP
#include <SurrealityCV/module/sink/opencv_window_sink.hpp>

scv::sink::OpenCVWindowSink::~OpenCVWindowSink() {
    cv::destroyAllWindows();
}

std::shared_ptr<scv::DataPacket> scv::sink::OpenCVWindowSink::process(std::shared_ptr<DataPacket> input) {
  auto frame = std::dynamic_pointer_cast<Frame>(input);
  if (!frame) return nullptr;

  cv::imshow("Output", frame->image);
  cv::waitKey(1);

  return std::move(frame);
}

#endif