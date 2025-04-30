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
  static constexpr const char* MODULE_NAME = "FrameExtractorPoints2D";
  DataType inputType() const override { return TYPE_POINTS_2D; }
  DataType outputType() const override { return TYPE_FRAME; }
  std::shared_ptr<scv::DataPacket> process(
      std::shared_ptr<scv::DataPacket> input) override;
};

/**
 * @brief Dead simple wrapper module that extracts the source frame from
 * a scv::Points3D.
 *
 */
class FrameExtractorPoints3D : public scv::Module {
 public:
  DataType inputType() const override { return TYPE_POINTS_2D; }
  DataType outputType() const override { return TYPE_FRAME; }
  std::shared_ptr<scv::DataPacket> process(
      std::shared_ptr<scv::DataPacket> input) override;
};

}  // namespace video
}  // namespace scv