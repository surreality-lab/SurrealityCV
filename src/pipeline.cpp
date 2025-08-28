#include <SurrealityCV/pipeline.hpp>
#include <thread>


scv::Pipeline::Pipeline(std::vector<std::shared_ptr<scv::Module>> modules)
    : modules_(std::move(modules)) {}

int scv::Pipeline::size() const noexcept { return static_cast<int>(modules_.size()); }

int scv::Pipeline::run_one() const {
  if (modules_.empty()) {
    return -1;
  }
  std::shared_ptr<scv::DataPacket> packet = nullptr;
  const std::size_t n = modules_.size();
  for (std::size_t i = 0; i < n; i++) {
    packet = modules_[i]->process(packet);
    if (!packet && i + 1 < n) {
      return static_cast<int>(i);
    }
  }
  return static_cast<int>(n);
}

void scv::Pipeline::run_sync() const {
  if (modules_.empty()) {
    throw std::runtime_error("No modules in pipeline.");
  }
  for (;;) {
    if (const int res = run_one(); res < modules_.size()) {
      throw std::runtime_error("We've hit a snag...");
    }
  }
}

void scv::Pipeline::run_async() {
  // Module check on the pipeline
  if (modules_.empty()) {
    thread_error_.store(-2, std::memory_order_relaxed);
    thread_running_.store(false, std::memory_order_release);
    return;
  }

  // Set to running
  thread_error_.store(-1, std::memory_order_relaxed);
  thread_running_.store(true, std::memory_order_release);

  // Check that the thread is still running
  while (thread_running_.load(std::memory_order_acquire)) {
    // Run this path
    if (const int res = run_one(); res < modules_.size()) {
      thread_error_.store(res, std::memory_order_relaxed);
      return;
    }
  }

  thread_running_.store(false, std::memory_order_release);
}

void scv::Pipeline::async_start() {
  // Ensure there's not already a thread running
  if (async_is_running()) {
    return;
  }
  thread_error_.store(-1, std::memory_order_relaxed);
  // If we had a thread before, but it's finished, join to wait until it's down
  if (thread_.joinable()) thread_.join();
  // Start the thread
  thread_ = std::thread(&Pipeline::run_async, this);
}

bool scv::Pipeline::async_is_running() {
  return thread_running_.load(std::memory_order_acquire);
}

void scv::Pipeline::async_stop() {
  thread_running_.store(false, std::memory_order_release);
}

int scv::Pipeline::async_error() {
  return thread_error_.load(std::memory_order_relaxed);
}

void scv::Pipeline::async_wait() {
  if (thread_.joinable()) {
    thread_.join();
  }
}

scv::Pipeline::~Pipeline() {
  async_stop();
  async_wait();
}

void scv::Pipeline::add_module(std::shared_ptr<scv::Module> module) {
  if (!module) throw std::invalid_argument("Null module");
  const bool first = modules_.empty();
  if (first) {
    if (module->inputType() != TYPE_NONE) {
      throw std::runtime_error("First module has input type other than none.");
    }
  } else {
    if (modules_.back()->outputType() != module->inputType()) {
      throw std::runtime_error("Module connection type mismatch");
    }
  }
  modules_.push_back(std::move(module));
}

std::shared_ptr<scv::Module>& scv::Pipeline::operator[](const std::size_t idx) {
  return modules_[idx];
}
