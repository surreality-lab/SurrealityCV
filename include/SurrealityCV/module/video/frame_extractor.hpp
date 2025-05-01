#pragma once
#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>

namespace scv {
namespace video {
/**
 * @brief Dead simple wrapper module that extracts the source frame from
 * a scv::Points2D.
 *
 */
class FrameExtractorPoints2D : public scv::Module {
 public:
  FrameExtractorPoints2D(const std::string& json_config = "") {};

  DataType inputType() const override { return TYPE_POINTS_2D; }
  DataType outputType() const override { return TYPE_FRAME; }
  std::shared_ptr<scv::DataPacket> process(
      std::shared_ptr<scv::DataPacket> input) override;
};
REGISTER_MODULE(FrameExtractorPoints2D);

/**
 * @brief Dead simple wrapper module that extracts the source frame from
 * a scv::Points3D.
 *
 */
class FrameExtractorPoints3D : public scv::Module {
 public:
 FrameExtractorPoints3D(const std::string& json_config = "") {};

  DataType inputType() const override { return TYPE_POINTS_2D; }
  DataType outputType() const override { return TYPE_FRAME; }
  std::shared_ptr<scv::DataPacket> process(
      std::shared_ptr<scv::DataPacket> input) override;
};
REGISTER_MODULE(FrameExtractorPoints3D);

}  // namespace video
}  // namespace scv