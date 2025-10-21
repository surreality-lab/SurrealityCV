#pragma once
#ifdef SUR_PLATFORM_DESKTOP
#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>

namespace scv::video {
    /**
   * @brief Simple OpenCV cv::VideoCapture based frame source. Requires
   * precalibration.
   *
   */
    class OpenCVVideoSource final : public scv::Module {
    public:
        explicit OpenCVVideoSource(const std::string &json_config);


        /**
       * @brief Construct a new OpenCV Video Source object.
       *
       * @param camera_index The index of the camera to open.
       * @param intrinsics The precalibrated intrinsics matrix.
       * @param extrinsics The extrinsics matrix of the camera (if known).
       */
        OpenCVVideoSource(int camera_index, cv::Mat intrinsics, cv::Mat extrinsics);

        /**
         * Construct a new OpenCV Video Source object.
         * @param camera_index The index of the camera to open.
         * @param intrinsics The precalibrated intrinsics matrix.
         * @param extrinsics The extrinsics matrix of the camera (if applicable).
         * @param distCoefs The distortion coefficients of the camera.
         */
        OpenCVVideoSource(int camera_index, cv::Mat intrinsics, cv::Mat extrinsics, cv::Mat distCoefs);

        /**
         * Construct a new OpenCV Video Source object.
         * @param camera_index The index of the camera to open.
         * @param intrinsics The precalibrated intrinsics matrix.
         */
        OpenCVVideoSource(int camera_index, cv::Mat intrinsics);

        [[nodiscard]] scv::DataType inputType() const override { return TYPE_NONE; }
        [[nodiscard]] scv::DataType outputType() const override { return TYPE_FRAME; }

        std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input) override;

    private:
        cv::VideoCapture cap_;
        cv::Mat intrinsics_, extrinsics_, distCoeffs_, rectificationMap1_, rectificationMap2_;
    };

    REGISTER_MODULE(OpenCVVideoSource);
}
#endif
