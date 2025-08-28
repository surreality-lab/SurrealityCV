#pragma once
#include <SurrealityCV/module/common.hpp>


namespace scv::sink {
    /**
     * @brief A basic debug sink that prints information about the received frame.
     * 
     */
    class DebugFrameSink final : public scv::Module {
        public:
        explicit DebugFrameSink(const std::string& json_config = "") {}

        [[nodiscard]] DataType inputType() const override { return TYPE_FRAME; }
        [[nodiscard]] DataType outputType() const override { return TYPE_FRAME; }

        std::shared_ptr<scv::DataPacket> process(
            std::shared_ptr<scv::DataPacket> input) override;
    };
    REGISTER_MODULE(DebugFrameSink);
}
