#pragma once
#include <SurrealityCV/module/common.hpp>
#include <nlohmann/json.hpp>

namespace scv::points3d {
    class PoseToPoints3D final : public scv::Module {
        public:
        PoseToPoints3D(const std::string &json_config);

        PoseToPoints3D(const std::map<int, std::vector<cv::Point3f>>& labels_to_points);

        [[nodiscard]] scv::DataType inputType() const override { return TYPE_POSES_3D; }
        [[nodiscard]] scv::DataType outputType() const override { return TYPE_POINTS_3D; }

        std::shared_ptr<scv::DataPacket> process(std::shared_ptr<DataPacket> input) override;

        private:
        std::map<int, cv::Mat> labels_to_points_;
    };
    REGISTER_MODULE(PoseToPoints3D);
}
