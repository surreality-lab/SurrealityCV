#pragma once
#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>

#include <nlohmann/json.hpp>

#include <memory>
#include <string>


namespace scv::pose3d {
    /**
     * @brief Basic planar marker PnP solve with IPPE. Markers must come with standard
     * index * 4 labels. 3D translations and rotations are provided in index * 2
     * notation (translation then rotation as Rodrigues vector).
     * 
     */
    class EZMarkerSolve final : public scv::Module {
    public:
        /**
         * @brief Construct a new EZMarkerSolve module
         * 
         * @param json_config Must provide "marker_size" key as the size of a marker.
         */
        explicit EZMarkerSolve(const std::string& json_config);

        /**
         * @brief Construct a new EZMarkerSolve module
         * 
         * @param marker_size Size of a given marker.
         */
        explicit EZMarkerSolve(float marker_size);

        [[nodiscard]] DataType inputType() const override { return TYPE_POINTS_2D; }
        [[nodiscard]] DataType outputType() const override { return TYPE_POSES_3D; }

        std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input) override;
    private:
        float marker_size_{};
        std::vector<cv::Point3f> marker_points_;
    };
    REGISTER_MODULE(EZMarkerSolve);
}
