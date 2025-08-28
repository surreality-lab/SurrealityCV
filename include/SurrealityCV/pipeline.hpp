#pragma once
#include <SurrealityCV/module/common.hpp>
#include <thread>

namespace scv {

/**
 * @brief A computer vision pipeline consisting of multiple scv::Module objects called in sequence.
 * 
 */
class Pipeline {
 public:
  Pipeline() = default;
  /**
   * @brief Construct a new Pipeline object from a preallocated vector of modules.
   * 
   * @param modules The modules in order to be called.
   */
  explicit Pipeline(std::vector<std::shared_ptr<scv::Module>> modules);

  /**
   * @brief Gets the size of the pipeline.
   * 
   * @return int The size of the pipeline.
   */
  [[nodiscard]] int size() const noexcept;
  /**
   * @brief Runs the pipeline once and returns the index of the last running module.
   * 
   * If this value is less than the length of the pipeline, something likely went wrong.
   * 
   * @return int The index of the last completed module.
   */
  int run_one() const;
  /**
   * @brief Runs the module synchronously in a while loop.
   * 
   *  Not recommended for anything other than testing.
   */
  void run_sync() const;

  /**
   * @brief Starts the pipeline in a separate thread.
   * 
   */
  void async_start();

  /**
   * @brief Returns whether the pipeline thread is currently running.
   * 
   * @return true The pipeline thread is running.
   * @return false The pipeline thread has either exited or been stopped.
   */
  bool async_is_running();

  /**
   * @brief Stops the pipeline thread (by setting a flag) and detaches it.
   * 
   */
  void async_stop();

  /**
   * @brief Gets the error within the pipeline thread. -1 indicates no error.
   * 
   * @return int -1 for no error, -2 for initialization error, the index of the errored module otherwise.
   */
  int async_error();

  /**
   * @brief Synchronously waits for pipeline thread to finish. Should only be used for testing.
   * 
   */
  void async_wait();

  /**
   * @brief Adds a new module to the end of the pipeline.
   * 
   * @param module The module to add to the pipeline.
   */
  void add_module(std::shared_ptr<scv::Module> module);

  /**
   * @brief Gets a module from the pipeline
   * 
   * @param idx The index of the module to get.
   * @return std::shared_ptr<scv::Module>& Reference to the module.
   */
  std::shared_ptr<scv::Module>& operator[](std::size_t idx);

  ~Pipeline();

 private:
  /**
   * @brief The job for the pipeline thread to run. Very similar to `run_sync()` but pays attention to flags and sets errors.
   * 
   */
  void run_async();

  std::vector<std::shared_ptr<scv::Module>> modules_;
  std::thread thread_;
  std::atomic<int> thread_error_{-1}; // -1 = no error, -2 = init error, >=0 module index
  std::atomic<bool> thread_running_{false};

};
}  // namespace scv