#pragma once
#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>


namespace scv::points2d {

/**
 * @brief A module that draws detected ArUco markers from a previous module on
 * the source_frame.
 *
 */
class DrawArucoMarkers final : public scv::Module {
 public:
  explicit DrawArucoMarkers(const std::string& json_config = "") {};

  [[nodiscard]] scv::DataType inputType() const override { return TYPE_POINTS_2D; }
  [[nodiscard]] scv::DataType outputType() const override { return TYPE_POINTS_2D; }

  std::shared_ptr<scv::DataPacket> process(
      std::shared_ptr<scv::DataPacket> input) override;
};
REGISTER_MODULE(DrawArucoMarkers);

} // namespace scv::points2d

