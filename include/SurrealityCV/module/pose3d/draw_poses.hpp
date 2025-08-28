#pragma once
#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>
#include <memory>
#include <string>


namespace scv::pose3d {
/**
 * @brief A module that draws poses from a previous module on the source_frame.
 *
 */
class DrawPoses final : public scv::Module {
public:
  explicit DrawPoses(const std::string &json_config);
  DrawPoses(float length, int thickness);
  explicit DrawPoses(float length);
  DrawPoses();

  [[nodiscard]] scv::DataType inputType() const override { return TYPE_POSES_3D; }
  [[nodiscard]] scv::DataType outputType() const override { return TYPE_POSES_3D; }

  std::shared_ptr<scv::DataPacket>
  process(std::shared_ptr<scv::DataPacket> input) override;

private:
    float length_;
    int thickness_;
};
REGISTER_MODULE(DrawPoses);
} // namespace scv::pose3d
