#ifdef SUR_PLATFORM_DESKTOP
#pragma once
#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>

namespace scv {
namespace video {

/**
 * @brief Simple OpenCV cv::VideoCapture based frame source. Requires
 * precalibration.
 *
 */
class OpenCVVideoSource : public scv::Module {
public:
  OpenCVVideoSource(const std::string& json_config);


  /**
   * @brief Construct a new OpenCV Video Source object.
   *
   * @param camera_index The index of the camera to open.
   * @param intrinsics The precalibrated intrinsics matrix.
   * @param extrinsics The extrinsics matrix of the camera (if known).
   */
  OpenCVVideoSource(int camera_index, cv::Mat intrinsics, cv::Mat extrinsics);

  scv::DataType inputType() const override { return TYPE_NONE; }
  scv::DataType outputType() const override { return TYPE_FRAME; }

  std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input) override;

private:
  cv::VideoCapture cap_;
  cv::Mat intrinsics_, extrinsics_;
};
REGISTER_MODULE(OpenCVVideoSource);

} // namespace video
} // namespace scv
#endif