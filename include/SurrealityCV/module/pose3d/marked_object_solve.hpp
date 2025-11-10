#pragma once
#include <SurrealityCV/module/common.hpp>
#include <nlohmann/json.hpp>

namespace scv::pose3d {
    /**
     * A module that solves for the pose of an object with markers on it at predefined locations.
     */
    class MarkedObjectSolve final : public scv::Module {
    public:
        /**
         * Construct a new MarkedObjectSolve module.
         * @param json_config The configuration for the module. Must have a key "objects", which is a list of
         * objects that each contain two keys: "marker_ids" (array of ints) and "points" (array of point objects
         * with floats having keys "x", "y", and "z"). "points" should be 4 times as long as "marker_ids" (4 corners
         * per marker). "method" can also be specified as "iterative" or "epnp". The iterative approach uses the prior
         * detected pose as the extrinsics guess for the next frame.
         */
        explicit MarkedObjectSolve(const std::string& json_config);

        /**
         * Construct a new MarkedObjectSolve module.
         * @param objects A vector (objects to track) of tuples of a vector of ints (marker labels to attend to)
         * and 3D points (the position of the corners of the marker). The std::vector<cv::Point3f> should have four
         * times the length of the std::vector<int> (4 corners per marker).
         * @param method The method to use to solve for the pose.
         */
        explicit MarkedObjectSolve(const std::vector<std::tuple<std::vector<int>, std::vector<cv::Point3f>>>& objects, cv::SolvePnPMethod method=cv::SOLVEPNP_ITERATIVE);

        [[nodiscard]] DataType inputType() const override { return TYPE_POINTS_2D; }
        [[nodiscard]] DataType outputType() const override { return TYPE_POSES_3D; }

        std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input) override;

    private:
        std::map<int, int> marker_ids_to_object_ids_;
        std::map<int, std::vector<cv::Point3f>> marker_ids_to_corner_positions_;

        // Used for lev-marquardt initial guesses
        std::map<int, std::tuple<cv::Vec3f, cv::Vec3f>> object_last_poses_;

        cv::SolvePnPMethod method_;
    };
    REGISTER_MODULE(MarkedObjectSolve);
}
