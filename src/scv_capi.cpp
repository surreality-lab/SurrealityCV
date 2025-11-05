#include <SurrealityCV/scv_capi.h>
#include <SurrealityCV/capi_singleton.hpp>
#include <SurrealityCV/buffer.hpp>

extern "C" {
    SURREALITYCV_API int SURREALITYCV_CALL scv_get_num_available_modules() {
        return scv::capi::CAPISingleton::getNumAvailableModules();
    }

    SURREALITYCV_API bool SURREALITYCV_CALL scv_get_module_name(int idx, char* str, int* len) {
        return scv::capi::CAPISingleton::getModuleName(idx, str, len);
    }

    SURREALITYCV_API SCVHandle SURREALITYCV_CALL scv_create_pipeline() {
        return scv::capi::CAPISingleton::getInstance().createPipeline();
    }

    SURREALITYCV_API bool SURREALITYCV_CALL scv_destroy_pipeline(const SCVHandle pl_handle) {
        return scv::capi::CAPISingleton::getInstance().destroyPipeline(pl_handle);
    }

    SURREALITYCV_API SCVHandle SURREALITYCV_CALL scv_create_module(const char* module_name, const char* json_config) {
        return scv::capi::CAPISingleton::getInstance().createModule(module_name, json_config);
    }

    SURREALITYCV_API bool SURREALITYCV_CALL scv_destroy_module(SCVHandle mod_handle) {
        return scv::capi::CAPISingleton::getInstance().destroyModule(mod_handle);
    }

    SURREALITYCV_API bool SURREALITYCV_CALL scv_add_module_to_pipeline(SCVHandle mod_handle, SCVHandle pl_handle) {
        return scv::capi::CAPISingleton::getInstance().addModuleToPipeline(mod_handle, pl_handle);
    }

    SURREALITYCV_API bool SURREALITYCV_CALL scv_pipeline_run_sync(SCVHandle pl_handle) {
        return scv::capi::CAPISingleton::getInstance().pipelineRunSync(pl_handle);
    }

    SURREALITYCV_API bool SURREALITYCV_CALL scv_pipeline_async_start(SCVHandle pl_handle) {
        return scv::capi::CAPISingleton::getInstance().pipelineAsyncStart(pl_handle);
    }

    SURREALITYCV_API bool SURREALITYCV_CALL scv_pipeline_async_is_running(SCVHandle pl_handle) {
        return scv::capi::CAPISingleton::getInstance().pipelineAsyncIsRunning(pl_handle);
    }

    SURREALITYCV_API bool SURREALITYCV_CALL scv_pipeline_async_stop(SCVHandle pl_handle) {
        return scv::capi::CAPISingleton::getInstance().pipelineAsyncStop(pl_handle);
    }

    SURREALITYCV_API int SURREALITYCV_CALL scv_pipeline_async_error(SCVHandle pl_handle) {
        return scv::capi::CAPISingleton::getInstance().pipelineAsyncError(pl_handle);
    }

    SURREALITYCV_API void SURREALITYCV_CALL scv_pipeline_async_wait(SCVHandle pl_handle) {
        scv::capi::CAPISingleton::getInstance().pipelineAsyncWait(pl_handle);
    }

    SURREALITYCV_API int SURREALITYCV_CALL scv_buffer_get_n_streams(SCVBuffer buf) {
        scv::Buffer* buffer = static_cast<scv::Buffer*>(buf);
        return static_cast<int>(buffer->getStreams().size());
    }

    SURREALITYCV_API SCVBufferType SURREALITYCV_CALL scv_buffer_get_stream_type(SCVBuffer buf, int idx) {
        scv::Buffer* buffer = static_cast<scv::Buffer*>(buf);
        auto streams = buffer->getStreams();
        if (idx < 0 || streams.size() <= idx) {
            return SCV_BUFFER_ERROR;
        }
        return static_cast<SCVBufferType>(streams[idx].getType());
    }

    SURREALITYCV_API int SURREALITYCV_CALL scv_buffer_get_stream_width(SCVBuffer buf, int idx) {
        scv::Buffer* buffer = static_cast<scv::Buffer*>(buf);
        auto streams = buffer->getStreams();
        if (idx < 0 || streams.size() <= idx) {
            return -1;
        }
        return streams[idx].getWidth();
    }

    SURREALITYCV_API int SURREALITYCV_CALL scv_buffer_get_stream_height(SCVBuffer buf, int idx) {
        scv::Buffer* buffer = static_cast<scv::Buffer*>(buf);
        auto streams = buffer->getStreams();
        if (idx < 0 || streams.size() <= idx) {
            return -1;
        }
        return streams[idx].getHeight();
    }

    SURREALITYCV_API int SURREALITYCV_CALL scv_buffer_get_stream_depth(SCVBuffer buf, int idx) {
        scv::Buffer* buffer = static_cast<scv::Buffer*>(buf);
        auto streams = buffer->getStreams();
        if (idx < 0 || streams.size() <= idx) {
            return -1;
        }
        return streams[idx].getDepth();
    }

    SURREALITYCV_API const void* SURREALITYCV_CALL scv_buffer_get_stream_data_ptr(SCVBuffer buf, int idx) {
        scv::Buffer* buffer = static_cast<scv::Buffer*>(buf);
        auto streams = buffer->getStreams();
        if (idx < 0 || streams.size() <= idx) {
            return nullptr;
        }
        return streams[idx].getDataPtr();
    }

    SURREALITYCV_API void SURREALITYCV_CALL scv_buffer_free(SCVBuffer buf) {
        scv::Buffer* buffer = static_cast<scv::Buffer*>(buf);
        delete buffer;
    }
}