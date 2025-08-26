#pragma once
#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>
#include <memory>
#include <string>

namespace scv {
namespace points3d {
/**
 * @brief A module that draws poses from a previous module on the source_frame.
 *
 */
class DrawPoses : public scv::Module {
public:
  DrawPoses(const std::string &json_config);
  DrawPoses(float length, int thickness);
  DrawPoses(float length);
  DrawPoses();

  scv::DataType inputType() const override { return TYPE_POSES_3D; }
  scv::DataType outputType() const override { return TYPE_POSES_3D; }

  std::shared_ptr<scv::DataPacket>
  process(std::shared_ptr<scv::DataPacket> input) override;

private:
    float length_;
    int thickness_;
};
REGISTER_MODULE(DrawPoses);
} // namespace points3d
} // namespace scv