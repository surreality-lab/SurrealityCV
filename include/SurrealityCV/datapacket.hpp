#pragma once
#include <memory>
#include <opencv2/opencv.hpp>
#include <vector>

namespace scv {

/**
 * @brief An enum representing the type of data stored within a scv::DataPacket.
 *
 */
enum DataType {
  TYPE_NONE,
  TYPE_FRAME,
  TYPE_POINTS_2D,
  TYPE_POINTS_3D,
  TYPE_POSES_3D,
  TYPE_FLOAT
};

enum class CoordinateConvention : uint8_t {
  LEFT_HANDED,
  RIGHT_HANDED
};

/**
 * @brief An abstract base class for data passed between modules.
 *
 */
class DataPacket {
public:
  virtual ~DataPacket() = default;

  /**
   * @brief The type of the data contained within this packet.
   *
   * @return DataType The type of data contained within this packet.
   */
  virtual DataType type() const = 0;
};

/**
 * @brief A frame of video captured from a video source.
 *
 */
class Frame : public DataPacket {
public:
  /**
   * @brief The image as a cv::Mat
   *
   */
  cv::Mat image;
  /**
   * @brief The 3x3 camera intrinsics matrix associated with the captured frame.
   *
   */
  cv::Mat intrinsics;
  /**
   * @brief The 4x4 camera extrinsics matrix associated with the captured frame.
   * May be unknown, in which case it should default to the 4x4 identity.
   *
   */
  cv::Mat extrinsics;

  /**
   * @brief The coordinate convention of the extrinsics. Left-handed is assumed if not otherwise changed.
   */
  CoordinateConvention coordinate_convention = CoordinateConvention::LEFT_HANDED;

  /**
   * @brief The timestamp of the frame in milliseconds since epoch. May be adjusted by future modules.
   *
   */
  long long timestamp;

  [[nodiscard]] DataType type() const override { return TYPE_FRAME; }
};

/**
 * @brief A set of 2D points selected from a video frame. Usually used for
 * identifying 2D objects like fiducial markers or curves.
 *
 */
class Points2D : public DataPacket {
public:
  /**
   * @brief The points represented as cv::Point2f objects.
   *
   */
  std::vector<cv::Point2f> points;
  /**
   * @brief Labels for the points as integers. May represent a marker ID and a
   * specific corner or a polygon edge index.
   *
   */
  std::vector<int> labels;
  /**
   * @brief The source frame from which these points were selected. May be
   * nullptr.
   *
   */
  std::shared_ptr<Frame> source_frame;

  DataType type() const override { return TYPE_POINTS_2D; }
};

/**
 * @brief A set of 3D points usually solved from a set of 2D points.
 *
 */
class Points3D : public DataPacket {
public:
  /**
   * @brief The points represented as cv::Point3f objects.
   *
   */
  std::vector<std::vector<cv::Point3f>> points;
  /**
   * @brief Labels for the points as integers. May represent marker IDs or some
   * other value.
   *
   */
  std::vector<int> labels;
  /**
   * @brief The source frame from which these points were selected. May be
   * nullptr.
   *
   */
  std::shared_ptr<Frame> source_frame;

  DataType type() const override { return TYPE_POINTS_3D; }
};

class Poses3D : public DataPacket {
public:
  /**
   * @brief The translations of the objects in X, Y, Z form.
   * 
   */
  std::vector<cv::Point3f> translations;
  /**
   * @brief The rotations of the objects in Rodrigues vector form.
   * 
   */
  std::vector<cv::Point3f> rotations;
  /**
   * @brief Labels for the points as integers. May represent marker IDs or some
   * other value.
   *
   */
  std::vector<int> labels;
  /**
   * @brief The source frame from which these points were selected. May be
   * nullptr.
   *
   */
  std::shared_ptr<Frame> source_frame;

  DataType type() const override { return TYPE_POSES_3D; }
};

} // namespace scv