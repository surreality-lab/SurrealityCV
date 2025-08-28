#pragma once
#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>
#include <memory>
#include <opencv2/objdetect/aruco_detector.hpp>
#include <opencv2/objdetect/aruco_dictionary.hpp>


namespace scv::points2d {

/**
 * @brief A basic ArUco marker detector module that finds 2D positions of ArUco
 * marker corners from a predefined dictionary.
 *
 */
class ArucoDetector final : public scv::Module {
 public:
 /**
  * @brief Construct a new Aruco Detector module from JSON configuration (CAPI functionality).
  * 
  * @param json_config JSON with key "dictionary_type" set to an int representing a dictionary type in OpenCV.
  */
  explicit ArucoDetector(const std::string& json_config);

  /**
   * @brief Construct a new Aruco Detector module.
   *
   * @param detector A pre-allocated ArUco marker detector
   * (cv::aruco::ArucoDetector).
   */
  explicit ArucoDetector(cv::aruco::ArucoDetector detector);
  /**
   * @brief Construct a new Aruco Detector module.
   *
   * @param detector_params Detector parameters for an cv::ArucoDetector.
   * @param dictionary A dictionary of markers to detect.
   */
  ArucoDetector(cv::aruco::DetectorParameters detector_params,
                cv::aruco::Dictionary dictionary);
  /**
   * @brief Construct a new Aruco Detector module.
   *
   * @param dictionary_type The id of the dictionary to use, like
   * cv::aruco::DICT_ARUCO_ORIGINAL.
   */
  explicit ArucoDetector(cv::aruco::PredefinedDictionaryType dictionary_type);

  [[nodiscard]] DataType inputType() const override { return TYPE_FRAME; }
  [[nodiscard]] DataType outputType() const override { return TYPE_POINTS_2D; }

  std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input) override;

 private:
  cv::aruco::ArucoDetector detector_;
  cv::aruco::DetectorParameters detector_params_;
  cv::aruco::Dictionary dictionary_;
};
REGISTER_MODULE(ArucoDetector);
} // namespace scv::points2d
