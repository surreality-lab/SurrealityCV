#pragma once
#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>


namespace scv::video {
/**
 * @brief Dead simple wrapper module that extracts the source frame from
 * a scv::Points2D.
 *
 */
class FrameExtractorPoints2D final : public scv::Module {
 public:
  explicit FrameExtractorPoints2D(const std::string& json_config = "") {};

  [[nodiscard]] DataType inputType() const override { return TYPE_POINTS_2D; }
  [[nodiscard]] DataType outputType() const override { return TYPE_FRAME; }
  std::shared_ptr<scv::DataPacket> process(
      std::shared_ptr<scv::DataPacket> input) override;
};
REGISTER_MODULE(FrameExtractorPoints2D);

/**
 * @brief Dead simple wrapper module that extracts the source frame from
 * a scv::Points3D.
 *
 */
class FrameExtractorPoints3D final : public scv::Module {
 public:
 explicit FrameExtractorPoints3D(const std::string& json_config = "") {};

  [[nodiscard]] DataType inputType() const override { return TYPE_POINTS_3D; }
  [[nodiscard]] DataType outputType() const override { return TYPE_FRAME; }
  std::shared_ptr<scv::DataPacket> process(
      std::shared_ptr<scv::DataPacket> input) override;
};
REGISTER_MODULE(FrameExtractorPoints3D);


class FrameExtractorPoses3D final : public scv::Module {
    public:
    explicit FrameExtractorPoses3D(const std::string& json_config = "") {};

    [[nodiscard]] DataType inputType() const override { return TYPE_POSES_3D; }
    [[nodiscard]] DataType outputType() const override { return TYPE_FRAME; }

    std::shared_ptr<scv::DataPacket> process(
        std::shared_ptr<scv::DataPacket> input) override;
};
    REGISTER_MODULE(FrameExtractorPoses3D);

} // namespace scv::video