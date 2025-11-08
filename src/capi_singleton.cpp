#include <SurrealityCV/module/common.hpp>
#include <SurrealityCV/pipeline.hpp>
#include <SurrealityCV/capi_singleton.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#if SUR_PLATFORM_HOLOLENS
#pragma push_macro("ERROR")
#undef ERROR
#endif

template <typename T>
unsigned int scv::capi::CAPISingleton::freeIndex(const std::vector<T>& vec) {
    auto it = std::find_if(vec.begin(), vec.end(), [](const T& ptr) {
        return ptr == nullptr;
    });
    if (it == vec.end()) return HANDLE_MAX;
    const unsigned int idx = static_cast<unsigned int>(std::distance(vec.begin(), it));
    return (idx >= HANDLE_MAX) ? HANDLE_MAX : idx;
}

scv::capi::CAPISingleton& scv::capi::CAPISingleton::getInstance() {
    static CAPISingleton instance;
    return instance;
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
    auto new_pl = std::make_shared<scv::Pipeline>();
    // Check for a free position
    const unsigned int free_pos = freeIndex(pipelines_);
    if (free_pos == HANDLE_MAX) {
        pipelines_.push_back(std::move(new_pl));
        return createHandle(PIPELINE, static_cast<unsigned int>(pipelines_.size() - 1));
    } else {
        pipelines_[free_pos] = std::move(new_pl);
        return createHandle(PIPELINE, free_pos);
    }
}

bool scv::capi::CAPISingleton::destroyPipeline(scv::capi::SCVHandle pl_handle) {
    if (handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return false;
    }
    const unsigned int idx = extractHandleValue(pl_handle);
    if (idx >= pipelines_.size()) {
        return false;
    }
    pipelines_[idx] = nullptr;
    return true;
}

int scv::capi::CAPISingleton::getNumAvailableModules() {
    return static_cast<int>(scv::Module::getAvailableModules().size());
}

bool scv::capi::CAPISingleton::getModuleName(const int idx, char* str, int* len) {
    // See https://stackoverflow.com/questions/42180736/how-to-marshal-an-out-string-from-native-code
    const auto& mods = scv::Module::getAvailableModules();
    if (!len || idx < 0 || static_cast<size_t>(idx) >= mods.size()) return false;

    const auto& name = mods[static_cast<size_t>(idx)];
    const int need = static_cast<int>(name.size() + 1);

    if (!str) {
        *len = need;
        return true;
    }
    if (*len < need) {
        return false;
    }

    std::memcpy(str, name.c_str(), static_cast<size_t>(need));
    return true;
}

scv::capi::SCVHandle scv::capi::CAPISingleton::createModule(const std::string& module_name, const std::string& json_config) {
    if (modules_.size() >= HANDLE_MAX) {
        return static_cast<scv::capi::SCVHandle>(scv::capi::SCVErrorType::VAL_TOO_LARGE);
    }
    // Create the module
    const std::shared_ptr<scv::Module> new_module = scv::Module::create(module_name, json_config);
    if (new_module == nullptr) {
        return static_cast<scv::capi::SCVHandle>(scv::capi::SCVErrorType::INVALID_MODULE_NAME);
    }
    // Check for a free position
    if (const unsigned int free_pos = freeIndex(modules_); free_pos == HANDLE_MAX) {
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
    const unsigned int idx = extractHandleValue(mod_handle);
    if (idx >= modules_.size()) {
        return false;
    }
    modules_[idx] = nullptr;
    return true;
}

bool scv::capi::CAPISingleton::addModuleToPipeline(scv::capi::SCVHandle mod_handle, scv::capi::SCVHandle pl_handle) const {
    if (handleType(mod_handle) != scv::capi::SCVHandleType::MODULE || handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return false;
    }
    const unsigned int mod_index = extractHandleValue(mod_handle);
    const unsigned int pl_index = extractHandleValue(pl_handle);
    // Bounds check
    if (mod_index >= modules_.size() || pl_index >= pipelines_.size() || modules_[mod_index] == nullptr || pipelines_[pl_index] == nullptr) {
        return false;
    }
    try {
        pipelines_[pl_index]->add_module(modules_[mod_index]);
        return true;
    } catch ([[maybe_unused]] const std::runtime_error& error) {
        return false;
    }
}

bool scv::capi::CAPISingleton::pipelineRunSync(const SCVHandle pl_handle) const {
    if (handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return false;
    }
    const int pl_index = extractHandleValue(pl_handle);
    if (pl_index >= pipelines_.size() || pipelines_[pl_index] == nullptr) {
        return false;
    }
    try {
        pipelines_[pl_index]->run_sync();
        return true;
    } catch ([[maybe_unused]] const std::runtime_error& error) {
        return false;
    }
}

bool scv::capi::CAPISingleton::pipelineAsyncStart(const scv::capi::SCVHandle pl_handle) const {
    if (handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return false;
    }
    const int pl_index = extractHandleValue(pl_handle);
    if (pl_index >= pipelines_.size() || pipelines_[pl_index] == nullptr) {
        return false;
    }
    pipelines_[pl_index]->async_start();
    return true;
}

bool scv::capi::CAPISingleton::pipelineAsyncIsRunning(const scv::capi::SCVHandle pl_handle) const {
    if (handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return false;
    }
    const int pl_index = extractHandleValue(pl_handle);
    if (pl_index >= pipelines_.size() || pipelines_[pl_index] == nullptr) {
        return false;
    }
    return pipelines_[pl_index]->async_is_running();
}

bool scv::capi::CAPISingleton::pipelineAsyncStop(const scv::capi::SCVHandle pl_handle) const {
    if (handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return false;
    }
    const int pl_index = extractHandleValue(pl_handle);
    if (pl_index >= pipelines_.size() || pipelines_[pl_index] == nullptr) {
        return false;
    }
    pipelines_[pl_index]->async_stop();
    return true;
}

int scv::capi::CAPISingleton::pipelineAsyncError(const scv::capi::SCVHandle pl_handle) const {
    if (handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return -3;
    }
    const int pl_index = extractHandleValue(pl_handle);
    if (pl_index >= pipelines_.size() || pipelines_[pl_index] == nullptr) {
        return -3;
    }
    return pipelines_[pl_index]->async_error();
}

void scv::capi::CAPISingleton::pipelineAsyncWait(const scv::capi::SCVHandle pl_handle) const {
    if (handleType(pl_handle) != scv::capi::SCVHandleType::PIPELINE) {
        return;
    }
    const int pl_index = extractHandleValue(pl_handle);
    if (pl_index >= pipelines_.size() || pipelines_[pl_index] == nullptr) {
        return;
    }
    pipelines_[pl_index]->async_wait();
}

#if SUR_PLATFORM_HOLOLENS
#pragma pop_macro("ERROR")
#endif