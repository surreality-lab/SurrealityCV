#include <SurrealityCV/buffer.hpp>
#include <memory>
#include <stdexcept>
#include <vector>

scv::BufferStream::BufferStream(cv::Mat mat, scv::BufferStreamDataType dtype) {
    type_ = dtype;
    width_ = mat.cols;
    height_ = mat.rows;
    depth_ = mat.channels();
    data_ = static_cast<void*>(mat.data);
}

scv::BufferStreamDataType scv::BufferStream::getType() {
    return type_;
}

int scv::BufferStream::getWidth() {
    return width_;
}

int scv::BufferStream::getHeight() {
    return height_;
}

int scv::BufferStream::getDepth() {
    return depth_;
}

void* scv::BufferStream::getDataPtr() {
    return data_;
}

scv::Buffer::Buffer(std::shared_ptr<scv::Frame> frame) {
    // So the basic idea here is that we maintain a vector of mats to keep their reference count >0. That way,
    // if the actual DataPacket is deallocated, the data pointer is still valid. However, this approach should
    // not incur any copies. Data copies are the bane of my existence, especially with frames. -G
    mats_ = std::vector<cv::Mat>();
    mats_.push_back(frame->image);
    mats_.push_back(frame->intrinsics);
    mats_.push_back(frame->extrinsics);

    streams_ = std::vector<scv::BufferStream>();
    streams_.push_back(scv::BufferStream(mats_[0], scv::BufferStreamDataType::BYTE));
    streams_.push_back(scv::BufferStream(mats_[1], scv::BufferStreamDataType::FLOAT));
    streams_.push_back(scv::BufferStream(mats_[2], scv::BufferStreamDataType::FLOAT));
}

scv::Buffer::Buffer(std::shared_ptr<scv::Points2D> points2d) {
    if (points2d->labels.size() != points2d->points.size()) {
        throw std::runtime_error("Labels and points were not the same size.");
    }
    // Another benefit of the mats vector is that we can create new mats to make our data easier to work with! 
    // Of course, this does incur copy overhead, but for points that's probably fine. A 2D points vector would
    // have to have 518,400 entries to match the same size as a 1920x1080 RGB frame. -GH
    mats_ = std::vector<cv::Mat>();
    mats_.push_back(cv::Mat(static_cast<int>(points2d->points.size()), 3, CV_32F));
    // Copy the point data
    for (int i = 0; i < points2d->points.size(); i++) {
        mats_[0].at<float>(i, 0) = static_cast<float>(points2d->labels[i]);
        mats_[0].at<float>(i, 1) = points2d->points[i].x;
        mats_[0].at<float>(i, 2) = points2d->points[i].y;
    }
    // Also save the frame in case they want it
    mats_.push_back(points2d->source_frame->image);

    streams_ = std::vector<scv::BufferStream>();
    streams_.push_back(scv::BufferStream(mats_[0], scv::BufferStreamDataType::FLOAT));
    streams_.push_back(scv::BufferStream(mats_[1], scv::BufferStreamDataType::BYTE));
}

scv::Buffer::Buffer(std::shared_ptr<scv::Points3D> points3d) {
    if (points3d->labels.size() != points3d->points.size()) {
        throw std::runtime_error("Labels and points were not the same size.");
    }
    mats_ = std::vector<cv::Mat>();
    mats_.push_back(cv::Mat(static_cast<int>(points3d->points.size()), 4, CV_32F));
    // Copy the point data
    for (int i = 0; i < points3d->points.size(); i++) {
        mats_[0].at<float>(i, 0) = static_cast<float>(points3d->labels[i]);
        mats_[0].at<float>(i, 1) = points3d->points[i].x;
        mats_[0].at<float>(i, 2) = points3d->points[i].y;
        mats_[0].at<float>(i, 3) = points3d->points[i].z;
    }
    mats_.push_back(points3d->source_frame->image);

    streams_ = std::vector<scv::BufferStream>();
    streams_.push_back(scv::BufferStream(mats_[0], scv::BufferStreamDataType::FLOAT));
    streams_.push_back(scv::BufferStream(mats_[1], scv::BufferStreamDataType::BYTE));
}

scv::Buffer::Buffer(std::shared_ptr<scv::Poses3D> poses3d) {
    if (poses3d->labels.size() != poses3d->rotations.size() || poses3d->labels.size() != poses3d->translations.size()) {
        throw std::runtime_error("Labels and poses were not the same size.");
    }
    mats_ = std::vector<cv::Mat>();
    mats_.push_back(cv::Mat(static_cast<int>(poses3d->labels.size()), 7, CV_32F));
    for (int i = 0; i < poses3d->labels.size(); i++) {
        mats_[0].at<float>(i, 0) = static_cast<float>(poses3d->labels[i]);
        mats_[0].at<float>(i, 1) = poses3d->rotations[i].x;
        mats_[0].at<float>(i, 2) = poses3d->rotations[i].y;
        mats_[0].at<float>(i, 3) = poses3d->rotations[i].z;
        mats_[0].at<float>(i, 4) = poses3d->translations[i].x;
        mats_[0].at<float>(i, 5) = poses3d->translations[i].y;
        mats_[0].at<float>(i, 6) = poses3d->translations[i].z;
    }
    mats_.push_back(poses3d->source_frame->image);

    streams_ = std::vector<scv::BufferStream>();
    streams_.push_back(scv::BufferStream(mats_[0], scv::BufferStreamDataType::FLOAT));
    streams_.push_back(scv::BufferStream(mats_[1], scv::BufferStreamDataType::BYTE));
}

const std::vector<scv::BufferStream>& scv::Buffer::getStreams() {
    return streams_;
}