#include <SurrealityCV/pipeline.hpp>

#include <typeinfo>

scv::Pipeline::Pipeline(std::vector<std::shared_ptr<scv::Module>> modules)
    : modules_(modules) {}

int scv::Pipeline::size() { return modules_.size(); };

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
  return modules_.size();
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
