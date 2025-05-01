#pragma once
#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>

namespace scv {
namespace points2d {

/**
 * @brief A module that draws detected ArUco markers from a previous module on
 * the source_frame.
 *
 */
class DrawArucoMarkers : public scv::Module {
 public:
  DrawArucoMarkers(const std::string& json_config = "") {};

  scv::DataType inputType() const override { return TYPE_POINTS_2D; }
  scv::DataType outputType() const override { return TYPE_POINTS_2D; }

  std::shared_ptr<scv::DataPacket> process(
      std::shared_ptr<scv::DataPacket> input) override;
};
REGISTER_MODULE(DrawArucoMarkers);

}  // namespace points2d
}  // namespace scv
