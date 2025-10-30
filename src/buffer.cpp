#include <SurrealityCV/buffer.hpp>
#include <memory>
#include <stdexcept>
#include <vector>

scv::BufferStream::BufferStream(const cv::Mat& mat, scv::BufferStreamDataType dtype)
  : type_(dtype),
    width_(mat.cols),
    height_(mat.rows),
    depth_(mat.channels()),
    data_(mat.data)  // with CV_Assert(mat.isContinuous())
{
    CV_Assert(mat.isContinuous());
}

scv::BufferStreamDataType scv::BufferStream::getType() const {
    return type_;
}

int scv::BufferStream::getWidth() const {
    return width_;
}

int scv::BufferStream::getHeight() const {
    return height_;
}

int scv::BufferStream::getDepth() const {
    return depth_;
}

const void *scv::BufferStream::getDataPtr() const {
    return data_;
}

scv::Buffer::Buffer(const std::shared_ptr<scv::Frame>& frame) {
    // So the basic idea here is that we maintain a vector of mats to keep their reference count >0. That way,
    // if the actual DataPacket is deallocated, the data pointer is still valid. However, this approach should
    // not incur any copies. Data copies are the bane of my existence, especially with frames. -G
    mats_ = std::vector<cv::Mat>();
    mats_.reserve(3);
    mats_.push_back(frame->image);
    mats_.push_back(frame->intrinsics);
    mats_.push_back(frame->extrinsics);

    streams_ = std::vector<scv::BufferStream>();
    streams_.reserve(3);
    streams_.emplace_back(mats_[0], scv::BufferStreamDataType::BYTE);
    streams_.emplace_back(mats_[1], scv::BufferStreamDataType::FLOAT);
    streams_.emplace_back(mats_[2], scv::BufferStreamDataType::FLOAT);
}

scv::Buffer::Buffer(const std::shared_ptr<scv::Points2D>& points2d) {
    const auto& labels = points2d->labels;
    const auto& points = points2d->points;
    if (labels.size() != points.size()) {
        throw std::runtime_error("Labels and points were not the same size.");
    }
    // Another benefit of the mats vector is that we can create new mats to make our data easier to work with! 
    // Of course, this does incur copy overhead, but for points that's probably fine. A 2D points vector would
    // have to have 518,400 entries to match the same size as a 1920x1080 RGB frame. -GH
    mats_.reserve(2);
    const int rows = static_cast<int>(points.size());
    mats_.emplace_back(rows, 3, CV_32F);
    CV_Assert(mats_[0].isContinuous());

    // Copy the point data
    for (int i = 0; i < rows; i++) {
        auto* r = mats_[0].ptr<float>(i);
        r[0] = static_cast<float>(labels[i]);
        r[1] = points[i].x;
        r[2] = points[i].y;
    }
    // Also save the frame in case they want it
    mats_.push_back(points2d->source_frame->image);

    streams_.reserve(2);
    streams_.emplace_back(mats_[0], scv::BufferStreamDataType::FLOAT);
    streams_.emplace_back(mats_[1], scv::BufferStreamDataType::BYTE);
}

scv::Buffer::Buffer(const std::shared_ptr<scv::Points3D>& points3d) {
    const auto& labels = points3d->labels;
    const auto& points = points3d->points;
    if (labels.size() != points.size()) {
        throw std::runtime_error("Labels and points were not the same size.");
    }

    mats_.reserve(2);
    // This is inefficient because we iterate twice, but I can't think of a better way
    size_t num_rows = 0;
    for (int i = 0; i < points.size(); i++) {
        num_rows += points[i].size();
    }

    mats_.emplace_back(num_rows, 4, CV_32F);
    // Copy the point data
    size_t row_accumulator = 0;
    for (int i = 0; i < labels.size(); i++) {
        for (int j = 0; j < points[i].size(); j++) {
            auto* r = mats_[0].ptr<float>(row_accumulator);
            r[0] = static_cast<float>(labels[i]);
            r[1] = points[i][j].x;
            r[2] = points[i][j].y;
            r[3] = points[i][j].z;
            row_accumulator++;
        }
    }
    mats_.push_back(points3d->source_frame->image);

    streams_.reserve(2);
    streams_.emplace_back(mats_[0], scv::BufferStreamDataType::FLOAT);
    streams_.emplace_back(mats_[1], scv::BufferStreamDataType::BYTE);
}

scv::Buffer::Buffer(const std::shared_ptr<scv::Poses3D>& poses3d) {
    const auto& labels = poses3d->labels;
    const auto& translations = poses3d->translations;
    const auto& rotations = poses3d->rotations;
    if (labels.size() != translations.size() || labels.size() != rotations.size()) {
        throw std::runtime_error("Labels and poses were not the same size.");
    }

    mats_.reserve(2);
    const int rows = static_cast<int>(labels.size());
    mats_.emplace_back(rows, 7, CV_32F);
    for (int i = 0; i < rows; i++) {
        auto* r = mats_[0].ptr<float>(i);
        r[0] = static_cast<float>(labels[i]);
        r[1] = rotations[i].x;
        r[2] = rotations[i].y;
        r[3] = rotations[i].z;
        r[4] = translations[i].x;
        r[5] = translations[i].y;
        r[6] = translations[i].z;
    }
    mats_.push_back(poses3d->source_frame->image);

    streams_.reserve(2);
    streams_.emplace_back(mats_[0], scv::BufferStreamDataType::FLOAT);
    streams_.emplace_back(mats_[1], scv::BufferStreamDataType::BYTE);
}

const std::vector<scv::BufferStream>& scv::Buffer::getStreams() const {
    return streams_;
}