#pragma once
#ifdef SUR_PLATFORM_DESKTOP
#include <SurrealityCV/module/common.hpp>


namespace scv::sink {
/**
 * @brief A video sink that opens an OpenCV window and shows each frame.
 *
 */
class OpenCVWindowSink final : public scv::Module {
 public:
  explicit OpenCVWindowSink(const std::string& json_config = "") {};

  ~OpenCVWindowSink() override;

  [[nodiscard]] DataType inputType() const override { return TYPE_FRAME; }
  [[nodiscard]] DataType outputType() const override { return TYPE_FRAME; }

  std::shared_ptr<scv::DataPacket> process(
      std::shared_ptr<DataPacket> input) override;
};
REGISTER_MODULE(OpenCVWindowSink);
} // namespace scv::sink



#endif