#pragma once
#include <SurrealityCV/datapacket.hpp>
#include <SurrealityCV/module/common.hpp>
#include <SurrealityCV/buffer.hpp>
#include <functional>
#include <memory>

/**
 * Griffin Thinking Space:
 * There comes a time when developers must make design decisions, and for better or worse, that's what I'm doing here.
 * Buffers are the only unmanaged pointers passed back to C#. I mean, we're just going to be corralling a vector of
 * std::unique_ptr objects in capi_singleton otherwise, there's literally no benefit and storage overhead. 
 * Nice C++ callbacks get cpp_callback_ with std::unique_ptr objects, while C callbacks get c_callback_. The other
 * must be nullptr. I would usually say "I don't make the rules," but I do here and I think this is right. If not,
 * future devs feel free to correct me! Or, in the words of Valve Developers, "too bad!"
 */

namespace scv::sink {
    class BufferCallbackSink : public scv::Module {
    public:
        /**
         * @brief Construct a new buffer callback sink module.
         *
         * @param json_config Must contain the key "cb_ptr" holding the pointer to a callback function as an integer.
         */
        explicit BufferCallbackSink(const std::string& json_config);

        /**
         * @brief Construct a new buffer callback sink module.
         *
         * @param cb A callback function.
         */
        explicit BufferCallbackSink(std::function<void (std::unique_ptr<scv::Buffer>)> cb); // I think a unique pointer is the right choice here? Only one person should be holding a reference to the buffer - GH

        /**
         * @brief Sets the callback of the module.
         *
         * @param callback A callback function.
         */
        void setCallback(std::function<void (std::unique_ptr<scv::Buffer>)> callback); // From CXX raw pointers shouldn't  be used... - GH

    protected:
        /**
         * @brief Crafts the buffer based on the type specified in the template and calls the callback.
         *
         * @tparam T The type that the buffer should be constructed with.
         * @param input The incoming data packet.
         * @return std::shared_ptr<DataPacket> nullptr always
         */
        template <typename T> // "that's a surprise tool that can help us later!" - GH
        std::shared_ptr<DataPacket> processType(std::shared_ptr<DataPacket> input);

    private:
        std::function<void (std::unique_ptr<scv::Buffer>)> cpp_callback_;
        std::function<void (void*, scv::Buffer*)> c_callback_;
        void* ctx_;
    };

    class FrameBufferCallbackSink final : public BufferCallbackSink {
    public:
        /**
         * @brief Construct a new buffer callback sink module.
         *
         * @param json_config Must contain the key "cb_ptr" holding the pointer to a callback function as an integer.
         */
        explicit FrameBufferCallbackSink(const std::string& json_config) : BufferCallbackSink(json_config) {}

        /**
         * @brief Construct a new buffer callback sink module.
         *
         * @param cb A callback function.
         */
        explicit FrameBufferCallbackSink(std::function<void (std::unique_ptr<scv::Buffer>)> cb) : BufferCallbackSink(cb) {}

        [[nodiscard]] DataType inputType() const override { return TYPE_FRAME; }
        [[nodiscard]] DataType outputType() const override { return TYPE_FRAME; }

        std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input) override;
    };
    REGISTER_MODULE(FrameBufferCallbackSink);

    class Points2DCallbackSink final : public BufferCallbackSink {
    public:
        /**
         * @brief Construct a new buffer callback sink module.
         *
         * @param json_config Must contain the key "cb_ptr" holding the pointer to a callback function as an integer.
         */
        explicit Points2DCallbackSink(const std::string& json_config) : BufferCallbackSink(json_config) {}

        /**
         * @brief Construct a new buffer callback sink module.
         *
         * @param cb A callback function.
         */
        explicit Points2DCallbackSink(std::function<void (std::unique_ptr<scv::Buffer>)> cb) : BufferCallbackSink(cb) {}

        [[nodiscard]] DataType inputType() const override { return TYPE_POINTS_2D; }
        [[nodiscard]] DataType outputType() const override { return TYPE_POINTS_2D; }

        std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input) override;
    };
    REGISTER_MODULE(Points2DCallbackSink);

    class Points3DCallbackSink final : public BufferCallbackSink {
    public:
        /**
         * @brief Construct a new buffer callback sink module.
         *
         * @param json_config Must contain the key "cb_ptr" holding the pointer to a callback function as an integer.
         */
        explicit Points3DCallbackSink(const std::string& json_config) : BufferCallbackSink(json_config) {}

        /**
         * @brief Construct a new buffer callback sink module.
         *
         * @param cb A callback function.
         */
        explicit Points3DCallbackSink(std::function<void (std::unique_ptr<scv::Buffer>)> cb) : BufferCallbackSink(cb) {}

        [[nodiscard]] DataType inputType() const override { return TYPE_POINTS_3D; }
        [[nodiscard]] DataType outputType() const override { return TYPE_POINTS_3D; }

        std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input) override;
    };
    REGISTER_MODULE(Points3DCallbackSink);

    class Poses3DCallbackSink final : public BufferCallbackSink {
    public:
        /**
         * @brief Construct a new buffer callback sink module.
         *
         * @param json_config Must contain the key "cb_ptr" holding the pointer to a callback function as an integer.
         */
        explicit Poses3DCallbackSink(const std::string& json_config) : BufferCallbackSink(json_config) {}

        /**
         * @brief Construct a new buffer callback sink module.
         *
         * @param cb A callback function.
         */
        explicit Poses3DCallbackSink(std::function<void (std::unique_ptr<scv::Buffer>)> cb) : BufferCallbackSink(cb) {}

        [[nodiscard]] DataType inputType() const override { return TYPE_POSES_3D; }
        [[nodiscard]] DataType outputType() const override { return TYPE_POSES_3D; }

        std::shared_ptr<scv::DataPacket> process(std::shared_ptr<scv::DataPacket> input) override;
    };
    REGISTER_MODULE(Poses3DCallbackSink);
}
