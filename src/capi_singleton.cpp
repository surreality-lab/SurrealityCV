#include <SurrealityCV/module/common.hpp>
#include <SurrealityCV/pipeline.hpp>
#include <SurrealityCV/capi_singleton.hpp>
#include <cstring>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>

// Static member initialization
scv::capi::CAPISingleton* scv::capi::CAPISingleton::instancePtr_ = nullptr; 
std::mutex scv::capi::CAPISingleton::mutex_;

template <typename T>
unsigned int scv::capi::CAPISingleton::freeIndex(std::vector<T> vec) {
    auto it = std::find_if(vec.begin(), vec.end(), [](const T& ptr) {
        return ptr == nullptr;
    });
    if (it != vec.end()) {
        unsigned int idx = static_cast<unsigned int>(std::distance(vec.begin(), it));
        if (idx >= HANDLE_MAX) {
            return HANDLE_MAX;
        }
        return idx;
    } else {
        return HANDLE_MAX;
    }
}

scv::capi::CAPISingleton* scv::capi::CAPISingleton::getInstance() {
    if (instancePtr_ == nullptr) {
        // Not a huge fan of lock_guard because I lose control. I'm a C developer after all... - GH
        std::lock_guard<std::mutex> lock(mutex_);
        if (instancePtr_ == nullptr) {
            instancePtr_ = new scv::capi::CAPISingleton();
        }
    }
    return instancePtr_;
}

scv::capi::SCVHandle scv::capi::CAPISingleton::createHandle(scv::capi::SCVHandleType type, unsigned int value) {
    // Don't hold more than 268,435,455 references please otherwise the data types get sad
    if (value > HANDLE_MAX) {
        return (static_cast<unsigned int>(scv::capi::SCVHandleType::ERROR) << 28) | scv::capi::SCVErrorType::VAL_TOO_LARGE;
    }
    // The first 4 bits (1 nybble) tell you the type of the handle. The rest tell you the value.
    return (static_cast<unsigned int>(type) << 28) | value;
}

scv::capi::SCVHandleType scv::capi::CAPISingleton::handleType(scv::capi::SCVHandle handle) {
    unsigned int type = handle >> 28;
    // Ensuring we have a valid type
    if (type >= scv::capi::SCVHandleType::HANDLE_COUNT) {
        return scv::capi::SCVHandleType::ERROR;
    }
    return static_cast<scv::capi::SCVHandleType>(type);
}

unsigned int scv::capi::CAPISingleton::extractHandleValue(scv::capi::SCVHandle handle) {
    return static_cast<unsigned int>(handle) & 0x0FFFFFFF;
}

scv::capi::SCVHandle scv::capi::CAPISingleton::createPipeline() {
    if (pipelines_.size() >= HANDLE_MAX) {
        return static_cast<scv::capi::SCVHandle>(scv::capi::SCVErrorType::VAL_TOO_LARGE);
    }
    // Allocate the pipeline
    std::shared_ptr<scv::Pipeline> new_pl = std::make_shared<scv::Pipeline>();
    // Check for a free position
    unsigned int free_pos = freeIndex(pipelines_);
    if (free_pos == HANDLE_MAX) {
        pipelines_.push_back(new_pl);
        return createHandle(PIPELINE, static_cast<unsigned int>(pipelines_.size() - 1));
    } else {
        pipelines_[free_pos] = new_pl;
        return createHandle(PIPELINE, free_pos);
    }
}

bool scv::capi::CAPISingleton::destroyPipeline(scv::capi::SCVHandle pl_handle) {
    if (handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return false;
    }
    unsigned int idx = extractHandleValue(pl_handle);
    if (idx > pipelines_.size()) {
        return false;
    }
    pipelines_[idx] = nullptr;
    return true;
}

int scv::capi::CAPISingleton::getNumAvailableModules() {
    return static_cast<int>(scv::Module::getAvailableModules().size());
}

bool scv::capi::CAPISingleton::getModuleName(int idx, char* str, int* len) {
    // See https://stackoverflow.com/questions/42180736/how-to-marshal-an-out-string-from-native-code
    std::vector<std::string> availableModules = scv::Module::getAvailableModules();
    if (idx < 0 || idx >= availableModules.size()) {
        return false;
    }
    std::string name = availableModules[idx];
    if (len == nullptr) {
        return false;
    }
    if (str == nullptr) {
        *len = static_cast<int>(name.length());
        return true;
    } else {
        if (*len < name.length()) {
            return false;
        }
        std::strcpy(str, name.c_str());
        return true;
    }
}

scv::capi::SCVHandle scv::capi::CAPISingleton::createModule(const std::string& module_name, const std::string& json_config) {
    if (modules_.size() >= HANDLE_MAX) {
        return static_cast<scv::capi::SCVHandle>(scv::capi::SCVErrorType::VAL_TOO_LARGE);
    }
    // Create the module
    std::shared_ptr<scv::Module> new_module = scv::Module::create(module_name, json_config);
    if (new_module == nullptr) {
        return static_cast<scv::capi::SCVHandle>(scv::capi::SCVErrorType::INVALID_MODULE_NAME);
    }
    // Check for a free position
    unsigned int free_pos = freeIndex(modules_);
    if (free_pos == HANDLE_MAX) {
        modules_.push_back(new_module);
        return createHandle(MODULE, static_cast<unsigned int>(modules_.size() - 1));
    } else {
        modules_[free_pos] = new_module;
        return createHandle(MODULE, free_pos);
    }
}

bool scv::capi::CAPISingleton::destroyModule(scv::capi::SCVHandle mod_handle) {
    if (handleType(mod_handle) != scv::capi::SCVHandleType::MODULE) {
        return false;
    }
    unsigned int idx = extractHandleValue(mod_handle);
    if (idx > modules_.size()) {
        return false;
    }
    modules_[idx] = nullptr;
    return true;
}

bool scv::capi::CAPISingleton::addModuleToPipeline(scv::capi::SCVHandle mod_handle, scv::capi::SCVHandle pl_handle) {
    if (handleType(mod_handle) != scv::capi::SCVHandleType::MODULE || handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return false;
    }
    unsigned int mod_index = extractHandleValue(mod_handle);
    unsigned int pl_index = extractHandleValue(pl_handle);
    // Bounds check
    if (mod_index >= modules_.size() || pl_index >= pipelines_.size() || modules_[mod_index] == nullptr || pipelines_[pl_index] == nullptr) {
        return false;
    }
    try {
        pipelines_[pl_index]->add_module(modules_[mod_index]);
        return true;
    } catch (const std::runtime_error& error) {
        return false;
    }
    return false;
}

bool scv::capi::CAPISingleton::pipelineRunSync(SCVHandle pl_handle) {
    if (handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return false;
    }
    int pl_index = extractHandleValue(pl_handle);
    if (pl_index >= pipelines_.size() || pipelines_[pl_index] == nullptr) {
        return false;
    }
    try {
        pipelines_[pl_index]->run_sync();
        return true;
    } catch (const std::runtime_error& error) {
        return false;
    }
    return false;
}

bool scv::capi::CAPISingleton::pipelineAsyncStart(scv::capi::SCVHandle pl_handle) {
    if (handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return false;
    }
    int pl_index = extractHandleValue(pl_handle);
    if (pl_index >= pipelines_.size() || pipelines_[pl_index] == nullptr) {
        return false;
    }
    pipelines_[pl_index]->async_start();
    return true;
}

bool scv::capi::CAPISingleton::pipelineAsyncIsRunning(scv::capi::SCVHandle pl_handle) {
    if (handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return false;
    }
    int pl_index = extractHandleValue(pl_handle);
    if (pl_index >= pipelines_.size() || pipelines_[pl_index] == nullptr) {
        return false;
    }
    return pipelines_[pl_index]->async_is_running();
}

bool scv::capi::CAPISingleton::pipelineAsyncStop(scv::capi::SCVHandle pl_handle) {
    if (handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return false;
    }
    int pl_index = extractHandleValue(pl_handle);
    if (pl_index >= pipelines_.size() || pipelines_[pl_index] == nullptr) {
        return false;
    }
    pipelines_[pl_index]->async_stop();
    return true;
}

int scv::capi::CAPISingleton::pipelineAsyncError(scv::capi::SCVHandle pl_handle) {
    if (handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return -3;
    }
    int pl_index = extractHandleValue(pl_handle);
    if (pl_index >= pipelines_.size() || pipelines_[pl_index] == nullptr) {
        return -3;
    }
    return pipelines_[pl_index]->async_error();
}

void scv::capi::CAPISingleton::pipelineAsyncWait(scv::capi::SCVHandle pl_handle) {
    if (handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return;
    }
    int pl_index = extractHandleValue(pl_handle);
    if (pl_index >= pipelines_.size() || pipelines_[pl_index] == nullptr) {
        return;
    }
    pipelines_[pl_index]->async_wait();
}