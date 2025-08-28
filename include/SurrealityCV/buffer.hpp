#pragma once
#include <SurrealityCV/datapacket.hpp>
#include <memory>
#include <opencv2/opencv.hpp>
#include <vector>

/*
Griffin Thinking Space:
A buffer is a dynamically-allocated storage structure that can contain frames,
Points2D, or Points3D. It is the job of the caller (pipeline manager) to free
the buffers (or maybe I should implement a buffer queue?).

There will be a BufferCallbackSinkModule that is configured with a 
function pointer such that the module will call the function with a handle
to the buffer. 

Buffers consist of streams, each stream has a data type and a stride size.

A FrameBuffer would have one stream (if monocular) and the stream would have a 

void frame_cb(SCVHandle frame_buffer) {
    // Assume a grayscale frame buffer (i'm lazy)
    int width = scv_framebuffer_get_width(frame_buffer);
    int height = scv_framebuffer_get_height(frame_buffer);
    unsigned char* b_data = scv_framebuffer_get_data(frame_buffer);
    
    // Allocate a local buffer for the frame
    unsigned char* l_data = (unsigned char*)malloc(width * height);

    // Data copy
    memcpy(l_data, b_data, width * height);

    // Deallocate the buffer
    scv_buffer_deallocate(frame_buffer);

    some_important_function(width, height, l_data);
}

void pts3d_cb(SCVHandle pts3d_buffer) {
    int n_items = scv_points3dbuffer_get_size(pts3d_buffer);
    
}

scv_create_module("FrameBufferCallbackSink", "{"callback": &frame_cb}")
*/

namespace scv {
    /**
     * @brief The datatype stored within a `BufferStream`.
     * 
     */
    enum BufferStreamDataType : int {
        BYTE,
        FLOAT,
        INT
    };

    /**
     * @brief A stream contained within a buffer. Effectively a wrapper around a `cv::Mat`.
     * 
     */
    class BufferStream {
        public:
        /**
         * @brief Creates a new BufferStream from a cv::Mat and a datatype.
         * 
         * @param mat The Mat to construct the BufferStream from.
         * @param dtype The datatype of the stream.
         */
        BufferStream(const cv::Mat& mat, scv::BufferStreamDataType dtype);

        /**
         * @brief Gets the type of a buffer stream.
         * 
         * @return BufferStreamDataType The type of the buffer stream.
         */
        BufferStreamDataType getType() const;
        /**
         * @brief Gets the width of the buffer stream.
         * 
         * @return int The width of the buffer stream.
         */
        int getWidth() const;
        /**
         * @brief Gets the height of the buffer stream.
         * 
         * @return int The height of the buffer stream.
         */
        int getHeight() const;
        /**
         * @brief Gets the depth/number of channels in the buffer stream (only really applies to frame streams).
         * 
         * @return int The depth/number of channels in the buffer stream.
         */
        int getDepth() const;
        /**
         * @brief Gets the data pointer of the buffer stream.
         * 
         * It is the responsibility of the caller to cast the pointer
         * to the correct type. It is not performed here to maintain good C compatibility.
         * 
         * @return void* A pointer to the beginning of the data.
         */
        const void *getDataPtr() const;

        private:
        BufferStreamDataType type_;
        int width_;
        int height_;
        int depth_;
        const void* data_ = nullptr;
    };

    /**
     * @brief A buffer containing a series of streams, each of which represent a cv::Mat.
     * 
     */
    class Buffer {
        public:
        /**
         * @brief Construct a new Buffer object from a Frame `DataPacket`.
         * 
         * @param frame The frame from which to create the buffer.
         */
        explicit Buffer(const std::shared_ptr<scv::Frame>& frame);
        /**
         * @brief Construct a new Buffer object from a Points2D `DataPacket`.
         * 
         * @param points2d The points2d from which to create the buffer.
         */
        explicit Buffer(const std::shared_ptr<scv::Points2D>& points2d);
        /**
         * @brief Construct a new Buffer object from a Points3D `DataPacket`.
         * 
         * @param points3d The points3d from which to create the buffer.
         */
        explicit Buffer(const std::shared_ptr<scv::Points3D>& points3d);

        /**
         * @brief Construct a new Buffer object from a Poses3D `DataPacket`.
         * @param poses3d The poses3d from which to create the buffer.
         */
        explicit Buffer(const std::shared_ptr<scv::Poses3D>& poses3d);

        /**
         * @brief Get the streams for this buffer.
         * 
         * @return const std::vector<BufferStream>& A vector of the streams in this buffer.
         */
        const std::vector<BufferStream>& getStreams() const;

        private:
        std::vector<BufferStream> streams_;
        std::vector<cv::Mat> mats_;
    };
}