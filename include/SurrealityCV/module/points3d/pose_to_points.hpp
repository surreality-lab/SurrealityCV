#pragma once
#include <SurrealityCV/module/common.hpp>
#include <nlohmann/json.hpp>

namespace scv::points3d {
    /**
     * @brief A module that takes in a set of points associated with a pose label and transforms
     * those points based on the pose.
     */
    class PoseToPoints3D final : public scv::Module {
        public:
        /**
         * @brief Creates a PoseToPoints3D module
         * @param json_config Must contain the key "labels_to_points", which is a list of objects that
         * have keys "label" and "points". "points" must be a list of point objects having floats with
         * keys "x", "y", and "z".
         */
        PoseToPoints3D(const std::string &json_config);

        /**
         * @brief Creates a PoseToPoints3D module
         * @param labels_to_points A map in which pose labels map to a vector of 3D points.
         */
        PoseToPoints3D(const std::map<int, std::vector<cv::Point3f>>& labels_to_points);

        [[nodiscard]] scv::DataType inputType() const override { return TYPE_POSES_3D; }
        [[nodiscard]] scv::DataType outputType() const override { return TYPE_POINTS_3D; }

        std::shared_ptr<scv::DataPacket> process(std::shared_ptr<DataPacket> input) override;

        private:
        std::map<int, cv::Mat> labels_to_points_;
    };
    REGISTER_MODULE(PoseToPoints3D);
}
