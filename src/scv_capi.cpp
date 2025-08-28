#include <SurrealityCV/scv_capi.h>
#include <SurrealityCV/capi_singleton.hpp>
#include <SurrealityCV/buffer.hpp>

int scv_get_num_available_modules() {
    return scv::capi::CAPISingleton::getNumAvailableModules();
}

bool scv_get_module_name(const int idx, char* str, int* len) {
    return scv::capi::CAPISingleton::getModuleName(idx, str, len);
}

SCVHandle scv_create_pipeline() {
    return scv::capi::CAPISingleton::getInstance().createPipeline();
}

bool scv_destroy_pipeline(const SCVHandle pl_handle) {
    return scv::capi::CAPISingleton::getInstance().destroyPipeline(pl_handle);
}

SCVHandle scv_create_module(const char* module_name, const char* json_config) {
    return scv::capi::CAPISingleton::getInstance().createModule(module_name, json_config);
}

bool scv_destroy_module(const SCVHandle mod_handle) {
    return scv::capi::CAPISingleton::getInstance().destroyModule(mod_handle);
}

bool scv_add_module_to_pipeline(const SCVHandle mod_handle, SCVHandle pl_handle) {
    return scv::capi::CAPISingleton::getInstance().addModuleToPipeline(mod_handle, pl_handle);
}

bool scv_pipeline_run_sync(const SCVHandle pl_handle) {
    return scv::capi::CAPISingleton::getInstance().pipelineRunSync(pl_handle);
}

bool scv_pipeline_async_start(const SCVHandle pl_handle) {
    return scv::capi::CAPISingleton::getInstance().pipelineAsyncStart(pl_handle);
}

bool scv_pipeline_async_is_running(SCVHandle pl_handle) {
    return scv::capi::CAPISingleton::getInstance().pipelineAsyncIsRunning(pl_handle);
}

bool scv_pipeline_async_stop(SCVHandle pl_handle) {
    return scv::capi::CAPISingleton::getInstance().pipelineAsyncStop(pl_handle);
}

int scv_pipeline_async_error(SCVHandle pl_handle) {
    return scv::capi::CAPISingleton::getInstance().pipelineAsyncError(pl_handle);
}

void scv_pipeline_async_wait(SCVHandle pl_handle) {
    scv::capi::CAPISingleton::getInstance().pipelineAsyncWait(pl_handle);
}

int scv_buffer_get_n_streams(SCVBuffer buf) {
    scv::Buffer* buffer = static_cast<scv::Buffer*>(buf);
    return static_cast<int>(buffer->getStreams().size());
}

SCVBufferType scv_buffer_get_stream_type(SCVBuffer buf, int idx) {
    scv::Buffer* buffer = static_cast<scv::Buffer*>(buf);
    auto streams = buffer->getStreams();
    if (idx < 0 || streams.size() <= idx) {
        return SCV_BUFFER_ERROR;
    }
    return static_cast<SCVBufferType>(streams[idx].getType());
}

int scv_buffer_get_stream_width(SCVBuffer buf, int idx) {
    scv::Buffer* buffer = static_cast<scv::Buffer*>(buf);
    auto streams = buffer->getStreams();
    if (idx < 0 || streams.size() <= idx) {
        return -1;
    }
    return streams[idx].getWidth();
}

int scv_buffer_get_stream_height(SCVBuffer buf, int idx) {
    scv::Buffer* buffer = static_cast<scv::Buffer*>(buf);
    auto streams = buffer->getStreams();
    if (idx < 0 || streams.size() <= idx) {
        return -1;
    }
    return streams[idx].getHeight();
}

int scv_buffer_get_stream_depth(SCVBuffer buf, int idx) {
    scv::Buffer* buffer = static_cast<scv::Buffer*>(buf);
    auto streams = buffer->getStreams();
    if (idx < 0 || streams.size() <= idx) {
        return -1;
    }
    return streams[idx].getDepth();
}

const void* scv_buffer_get_stream_data_ptr(SCVBuffer buf, int idx) {
    scv::Buffer* buffer = static_cast<scv::Buffer*>(buf);
    auto streams = buffer->getStreams();
    if (idx < 0 || streams.size() <= idx) {
        return nullptr;
    }
    return streams[idx].getDataPtr();
}

void scv_buffer_free(SCVBuffer buf) {
    scv::Buffer* buffer = static_cast<scv::Buffer*>(buf);
    delete buffer;
}