#include <SurrealityCV/scv_capi.h>
#include <stdio.h>

void basicCb(SCVBuffer buf) {
    printf("New buffer!\n");
    int streams = scv_buffer_get_n_streams(buf);
    for (int i = 0; i < streams; i++) {
        printf("Stream %d:\n", i);
        printf("  Width: %d\n", scv_buffer_get_stream_width(buf, i));
        printf("  Height: %d\n", scv_buffer_get_stream_height(buf, i));
        printf("  Depth: %d\n", scv_buffer_get_stream_depth(buf, i));
        printf("  Data Address: %p\n", scv_buffer_get_stream_data_ptr(buf, i));
        printf("\n");
    }
}

int main() {
    SCVBufferCallback cb = basicCb;
    unsigned long long cb_addr = (unsigned long long)cb;
    char cb_config[128];
    sprintf(cb_config, "{\"cb_ptr\": %llu}", cb_addr);

    printf("Num modules: %d\n", scv_get_num_available_modules());

    printf("Initializing modules...\n");
    SCVHandle start = scv_create_module("OpenCVVideoSource", "{\"camera_index\": 1, \"intrinsics\": [[2, 0, 0], [0, 2, 0], [0, 0, 2]]}");
    SCVHandle end = scv_create_module("FrameBufferCallbackSink", cb_config);
    printf("Initializing pipeline...\n");
    SCVHandle pipeline = scv_create_pipeline();
    scv_add_module_to_pipeline(start, pipeline);
    scv_add_module_to_pipeline(end, pipeline);
    printf("Starting pipeline...\n");
    scv_pipeline_run_sync(pipeline);
    return 0;
}