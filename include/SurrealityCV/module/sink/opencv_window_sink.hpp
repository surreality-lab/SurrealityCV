#ifdef SUR_PLATFORM_DESKTOP
#pragma once
#include <SurrealityCV/module/common.hpp>

namespace scv {
namespace sink {
/**
 * @brief A video sink that opens an OpenCV window and shows each frame.
 *
 */
class OpenCVWindowSink : public scv::Module {
 public:
  OpenCVWindowSink(const std::string& json_config = "") {};

  ~OpenCVWindowSink();

  DataType inputType() const override { return TYPE_FRAME; }
  DataType outputType() const override { return TYPE_FRAME; }

  std::shared_ptr<scv::DataPacket> process(
      std::shared_ptr<DataPacket> input) override;
};
REGISTER_MODULE(OpenCVWindowSink);
}  // namespace sink

}  // namespace scv

#endif