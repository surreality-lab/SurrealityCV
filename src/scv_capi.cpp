#include <SurrealityCV/scv_capi.h>
#include <SurrealityCV/capi_singleton.hpp>

int scv_get_num_available_modules() {
    return scv::capi::CAPISingleton::getNumAvailableModules();
}

bool scv_get_module_name(int idx, char* str, int* len) {
    return scv::capi::CAPISingleton::getModuleName(idx, str, len);
}

SCVHandle scv_create_pipeline() {
    return scv::capi::CAPISingleton::getInstance()->createPipeline();
}

bool scv_destroy_pipeline(SCVHandle pl_handle) {
    return scv::capi::CAPISingleton::getInstance()->destroyPipeline(pl_handle);
}

SCVHandle scv_create_module(const char* module_name, const char* json_config) {
    return scv::capi::CAPISingleton::getInstance()->createModule(module_name, json_config);
}

bool scv_destroy_module(SCVHandle mod_handle) {
    return scv::capi::CAPISingleton::getInstance()->destroyModule(mod_handle);
}

bool scv_add_module_to_pipeline(SCVHandle mod_handle, SCVHandle pl_handle) {
    return scv::capi::CAPISingleton::getInstance()->addModuleToPipeline(mod_handle, pl_handle);
}

bool scv_pipeline_run_sync(SCVHandle pl_handle) {
    return scv::capi::CAPISingleton::getInstance()->pipelineRunSync(pl_handle);
}

bool scv_pipeline_async_start(SCVHandle pl_handle) {
    return scv::capi::CAPISingleton::getInstance()->pipelineAsyncStart(pl_handle);
}

bool scv_pipeline_async_is_running(SCVHandle pl_handle) {
    return scv::capi::CAPISingleton::getInstance()->pipelineAsyncIsRunning(pl_handle);
}

bool scv_pipeline_async_stop(SCVHandle pl_handle) {
    return scv::capi::CAPISingleton::getInstance()->pipelineAsyncStop(pl_handle);
}

int scv_pipeline_async_error(SCVHandle pl_handle) {
    return scv::capi::CAPISingleton::getInstance()->pipelineAsyncError(pl_handle);
}

void scv_pipeline_async_wait(SCVHandle pl_handle) {
    scv::capi::CAPISingleton::getInstance()->pipelineAsyncWait(pl_handle);
}