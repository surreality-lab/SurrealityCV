#pragma once
#include <SurrealityCV/module/common.hpp>

namespace scv {
namespace sink {
    /**
     * @brief A basic debug sink that prints information about the received frame.
     * 
     */
    class DebugFrameSink : public scv::Module {
        public:
        DebugFrameSink(const std::string& json_config = "") {};

        DataType inputType() const override { return TYPE_FRAME; };
        DataType outputType() const override { return TYPE_NONE; }

        std::shared_ptr<scv::DataPacket> process(
            std::shared_ptr<scv::DataPacket> input) override;
    };
    REGISTER_MODULE(DebugFrameSink);
}
}