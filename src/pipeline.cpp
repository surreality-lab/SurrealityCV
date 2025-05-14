#include <SurrealityCV/pipeline.hpp>
#include <thread>


scv::Pipeline::Pipeline(std::vector<std::shared_ptr<scv::Module>> modules)
    : modules_(modules) {}

int scv::Pipeline::size() { return (int)modules_.size(); };

int scv::Pipeline::run_one() {
  if (modules_.size() == 0) {
    return -1;
  }
  std::shared_ptr<scv::DataPacket> packet = nullptr;
  for (int i = 0; i < modules_.size(); i++) {
    packet = modules_[i]->process(packet);
    if (packet == nullptr && i != modules_.size() - 1) {
      return i;
    }
  }
  return (int)modules_.size();
}

void scv::Pipeline::run_sync() {
  if (modules_.size() == 0) {
    throw std::runtime_error("No modules in pipeline.");
  }
  while (true) {
    int res = this->run_one();
    if (res < modules_.size()) {
      throw std::runtime_error("We've hit a snag...");
    }
  }
}

void scv::Pipeline::run_async() {
  status_lock_.lock();
  // Module check on the pipeline
  if (modules_.size() == 0) {
    thread_error_ = -2;
    status_lock_.unlock();
    return;
  }
  // Set to running
  thread_running_ = true;
  status_lock_.unlock();
  while (true) {
    // Lock the status
    status_lock_.lock();
    // Check that the thread is still running
    if (!thread_running_) {
      status_lock_.unlock();
      return;
    }
    status_lock_.unlock();
    int res = this->run_one();
    if (res < modules_.size()) {
      status_lock_.lock();
      thread_error_ = res;
      status_lock_.unlock();
      return;
    }
  }
}

void scv::Pipeline::async_start() {
  // Ensure there's not already a thread running
  if (async_is_running()) {
    return;
  }
  // Start the thread
  thread_ = std::thread(&scv::Pipeline::run_async, this);
}

bool scv::Pipeline::async_is_running() {
  status_lock_.lock();
  bool status = thread_running_;
  status_lock_.unlock();
  return status;
}

void scv::Pipeline::async_stop() {
  status_lock_.lock();
  thread_running_ = false;
  status_lock_.unlock();
  thread_.detach();
}

int scv::Pipeline::async_error() {
  status_lock_.lock();
  int error = thread_error_;
  status_lock_.unlock();
  return error;
}

void scv::Pipeline::async_wait() {
  if (thread_.joinable()) {
    thread_.join();
  }
}

void scv::Pipeline::add_module(std::shared_ptr<scv::Module> module) {
  if (modules_.size() == 0) {
    if (module->inputType() != TYPE_NONE) {
      throw std::runtime_error("First module has input type other than none.");
    }
    modules_.push_back(module);
  } else {
    if (modules_[modules_.size() - 1]->outputType() != module->inputType()) {
      throw std::runtime_error("Module connection type mismatch");
    }
    modules_.push_back(module);
  }
}

std::shared_ptr<scv::Module>& scv::Pipeline::operator[](std::size_t idx) {
  return modules_[idx];
}
