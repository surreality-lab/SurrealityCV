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
   * @brief Creates a new Module subclass from the module name.
   *
   * @param type The name of the module to be instantiated.
   * @param json_config The JSON configuration for this module.
   * @return std::shared_ptr<scv::Module> A shared pointer to the created
   * module. Can be dynamically casted if necessary.
   */
  static std::shared_ptr<scv::Module> create(const std::string& type,
                                             const std::string& json_config);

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
  [[nodiscard]] virtual DataType inputType() const = 0;

  /**
   * @brief The output type of the module.
   *
   * @return DataType The output type of the module.
   */
  [[nodiscard]] virtual DataType outputType() const = 0;

  /**
   * @brief Registrar struct for each of the modules that extend this class.
   *
   * @tparam T The type of module that will be registered.
   */
  template <typename T>
  struct Registrar {
    explicit Registrar(const std::string& type_name) {
      getFactoryMap()[type_name] = [](const std::string& json) { return std::make_shared<T>(json); };
    }
  };

  /**
   * @brief Gets the factory map for this
   *
   * @return std::map<std::string, std::shared_ptr<Module>(*)(const
   * std::string&)>& The factory map of modules to their constructors.
   */
  static std::map<std::string, std::shared_ptr<Module> (*)(const std::string&)>&
  getFactoryMap();

  static std::vector<std::string> getAvailableModules();

 protected:
  explicit Module() = default;
};
}  // namespace scv

/**
 * @brief Macro that automatically registers modules with the module factory
 * map.
 *
 */
#define REGISTER_MODULE(T)                                                     \
  namespace {                                                                  \
  struct T##RegistrarShim {                                                    \
    T##RegistrarShim() {                                                       \
      scv::Module::getFactoryMap()[#T] =                                       \
          [](const std::string& json) -> std::shared_ptr<scv::Module> {        \
            return std::make_shared<T>(json);                                  \
          };                                                                   \
    }                                                                          \
  } global_##T##RegistrarShim;                                                 \
  }