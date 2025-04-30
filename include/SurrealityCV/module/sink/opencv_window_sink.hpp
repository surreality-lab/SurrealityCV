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
  static constexpr const char* MODULE_NAME = "OpenCVWindowSink";

  ~OpenCVWindowSink();

  DataType inputType() const override { return TYPE_FRAME; }
  DataType outputType() const override { return TYPE_NONE; }

  std::shared_ptr<scv::DataPacket> process(
      std::shared_ptr<DataPacket> input) override;
};
}  // namespace sink
}  // namespace scv