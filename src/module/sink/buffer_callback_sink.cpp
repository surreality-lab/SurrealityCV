#include <SurrealityCV/module/sink/buffer_callback_sink.hpp>
#include <functional>
#include <memory>
#include <nlohmann/json.hpp>
#include <utility>

scv::sink::BufferCallbackSink::BufferCallbackSink(const std::string& json_config) {
    // Parse the JSON config
    auto parsed_config = nlohmann::json::parse(json_config);
    if (parsed_config.contains("ctx") && parsed_config["ctx"].is_number_integer()) {
        // Get the ctx address as a long long and reinterpret_cast it into a void ptr
        const unsigned long long ctx_address = parsed_config["ctx"].get<unsigned long long>();
        // This is like the least type safe code I've ever written, jeez -GH
        ctx_ = reinterpret_cast<void*>(ctx_address);
    } else {
        // No context
        ctx_ = nullptr;
    }
    // Ensure that the callback pointer is an address 
    if (parsed_config.contains("cb_ptr") && parsed_config["cb_ptr"].is_number_integer()) {
        // Get the address as a long long and reinterpret_cast that thing into a function pointer
        const unsigned long long cb_ptr_address = parsed_config["cb_ptr"].get<unsigned long long>();
        auto *cb_ptr = reinterpret_cast<void (*)(void*, scv::Buffer*)>(cb_ptr_address);
        // Cast it to a nicer std::function
        c_callback_ = cb_ptr;
        cpp_callback_ = nullptr;
    } else {
        // Do nothing, I guess
        c_callback_ = nullptr;
        cpp_callback_ = nullptr;
    }
}

scv::sink::BufferCallbackSink::BufferCallbackSink(std::function<void (std::unique_ptr<scv::Buffer>)> cb) {
    cpp_callback_ = std::move(cb);
    c_callback_ = nullptr;
    ctx_ = nullptr;
}

void scv::sink::BufferCallbackSink::setCallback(std::function<void (std::unique_ptr<scv::Buffer>)> callback) {
    cpp_callback_ = std::move(callback);
    c_callback_ = nullptr;
    ctx_ = nullptr;
}

template <typename T>
std::shared_ptr<scv::DataPacket> scv::sink::BufferCallbackSink::processType(std::shared_ptr<scv::DataPacket> input) {
    std::shared_ptr<T> data = std::dynamic_pointer_cast<T>(input);
    if (!data) return nullptr;

    std::unique_ptr<scv::Buffer> buf = std::make_unique<scv::Buffer>(data);
    // Call the corresponding callback
    if (c_callback_ != nullptr) {
        c_callback_(ctx_, buf.release());
    } else if (cpp_callback_ != nullptr) {
        cpp_callback_(std::move(buf));
    }

    return std::move(input);
}

std::shared_ptr<scv::DataPacket> scv::sink::FrameBufferCallbackSink::process(std::shared_ptr<scv::DataPacket> input) {
    // See what I meant about the template? Magic... - GH
    return processType<scv::Frame>(input);
}

std::shared_ptr<scv::DataPacket> scv::sink::Points2DCallbackSink::process(std::shared_ptr<scv::DataPacket> input) {
    return processType<scv::Points2D>(input);
}

std::shared_ptr<scv::DataPacket> scv::sink::Points3DCallbackSink::process(std::shared_ptr<scv::DataPacket> input) {
    return processType<scv::Points3D>(input);
}

std::shared_ptr<scv::DataPacket> scv::sink::Poses3DCallbackSink::process(std::shared_ptr<scv::DataPacket> input) {
    return processType<scv::Poses3D>(input);
}