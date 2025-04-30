#pragma once
#include <SurrealityCV/datapacket.hpp>
#include <memory>

namespace scv {

/**
 * @brief The base class for a pipeline module. Modules should perform a data
 * manipulation task, whether that's data capture, detection, or solve.
 *
 */
class Module {
 public:
  virtual ~Module() = default;

  /**
   * @brief Process the incoming cv::DataPacket and return the result as a
   * cv::DataPacket.
   *
   * @param input The cv::DataPacket from the prior module or nullptr.
   * @return std::shared_ptr<DataPacket> The data packet result from this phase
   * of execution.
   */
  virtual std::shared_ptr<DataPacket> process(
      std::shared_ptr<DataPacket> input) = 0;

  /**
   * @brief The input type of the module.
   *
   * @return DataType The input type of the module.
   */
  virtual DataType inputType() const = 0;
  /**
   * @brief The output type of the module.
   *
   * @return DataType The output type of the module.
   */
  virtual DataType outputType() const = 0;
  };

}  // namespace scv