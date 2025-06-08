#ifndef __cplusplus
#include <stdbool.h>
#endif
#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The maximum value for a handle because of the type stored in the first nybble.
 * 
 */
const unsigned int HANDLE_MAX = 0x0FFFFFFF;

/**
 * @brief A handle to a SurrealityCV object that's managed by the singleton.
 * 
 */
typedef unsigned int SCVHandle;

/**
 * @brief A buffer which consists of data provided in a series of streams (matrices) of
 * different types. This is the only unmanaged pointer that is passed to C code, and the
 * caller must manage buffer lifetime with `scv_buffer_free`.
 */
typedef void* SCVBuffer;

/**
 * @brief The different types a buffer stream object can have.
 * 
 */
enum SCVBufferType {
    BYTE,
    FLOAT,
    INT,
    ERROR
};

/**
 * @brief A typedef provided for convenience for a buffer callback function pointer.
 * 
 */
typedef void (*SCVBufferCallback)(SCVBuffer);


/**
 * @brief Gets the number of available modules. Usually followed by a call to `getModuleName`.
 * 
 * @return int The number of available modules.
 */
int scv_get_num_available_modules();

/**
 * @brief Gets the name of the module at the supplied index.
 * 
 * @param idx The index of the module name to get 
 * @param str A pointer to a buffer where the name will be copied to, or nullptr for getting the length
 * @param len A pointer to an int representing the length of the string/the size of the buffer
 * @return true Success
 * @return false Error (usually buffer too small or invalid index)
 */
bool scv_get_module_name(int idx, char* str, int* len);




/**
 * @brief Create a new, blank Pipeline object.
 * 
 * @return SCVHandle A handle to this Pipeline object.
 */
SCVHandle scv_create_pipeline();

/**
 * @brief Destroys a Pipeline object (by setting it to `nullptr` in the vector)
 * 
 * @param pl_handle A handle to a Pipeline object
 * @return true Successfully removed Pipeline
 * @return false Could not destroy Pipeline
 */
bool scv_destroy_pipeline(SCVHandle pl_handle);


/**
 * @brief Create a new Module object.
 * 
 * @param module_name The name of the module to create
 * @param json_config The JSON config for the module (if applicable)
 * @return SCVHandle A handle to the newly created Module
 */
SCVHandle scv_create_module(const char* module_name, const char* json_config);

/**
 * @brief Destroys a Module object by setting it to nullptr in the vector
 * 
 * @param mod_handle A handle to the module
 * @return true The module was successfully destroyed
 * @return false The module could not be destroyed
 */
bool scv_destroy_module(SCVHandle mod_handle);



/**
 * @brief Adds a module to a pipeline (assuming both preallocated)
 * 
 * @param mod_handle A handle to the module
 * @param pl_handle A handle to the pipeline
 * @return true The module was added successfully
 * @return false The module could not be added
 */
bool scv_add_module_to_pipeline(SCVHandle mod_handle, SCVHandle pl_handle);

/**
 * @brief Runs a pipeline synchronously (indefinitely). Should only ever be used for testing.
 * 
 * @param pl_handle A handle to a pipeline
 * @return true Successfully ran (will never happen because the function loops forever)
 * @return false Encountered an error
 */
bool scv_pipeline_run_sync(SCVHandle pl_handle);





/**
 * @brief Starts a new thread for this pipeline to run.
 * 
 * @param pl_handle A handle to a pipeline
 * @return true Start signal sent to pipeline
 * @return false Invalid handle
 */
bool scv_pipeline_async_start(SCVHandle pl_handle);

/**
 * @brief Thread-safe check whether the pipeline is running or not.
 * 
 * @param pl_handle A handle to the piepline
 * @return true The pipeline is running
 * @return false The pipeline is not running or invalid handle
 */
bool scv_pipeline_async_is_running(SCVHandle pl_handle);

/**
 * @brief Requests for a pipeline to stop async execution.
 * 
 * @param pl_handle A handle to the pipeline
 * @return true Stop signal successfully sent
 * @return false Invalid handle
 */
bool scv_pipeline_async_stop(SCVHandle pl_handle);

/**
 * @brief Thread-safe check for a pipeline error while running async.
 * 
 * @param pl_handle A handle to the pipeline
 * @return int -3 for invalid handle, -2 for initialization error, -1 for no error, otherwise the index of the errored module
 */
int scv_pipeline_async_error(SCVHandle pl_handle);

/**
 * @brief Converts an async pipeline to a sync pipeline (or otherwise waits for pipeline to exit).
 * 
 * @param pl_handle A handle to the pipeline
 */
void scv_pipeline_async_wait(SCVHandle pl_handle);




/**
 * @brief Gets the number of streams in a buffer object.
 * 
 * @param buf The buffer object.
 * @return int The number of streams in the buffer.
 */
int scv_buffer_get_n_streams(SCVBuffer buf);

/**
 * @brief Gets the type of a stream within a buffer.
 * 
 * @param buf The buffer object.
 * @param idx The index of the stream.
 * @return SCVBufferType The type of the stream.
 */
enum SCVBufferType scv_buffer_get_stream_type(SCVBuffer buf, int idx);

/**
 * @brief Gets the width of a stream within a buffer.
 * 
 * @param buf The buffer object.
 * @param idx The index of the stream.
 * @return int The width of the stream.
 */
int scv_buffer_get_stream_width(SCVBuffer buf, int idx);

/**
 * @brief Gets the height of a stream within a buffer.
 * 
 * @param buf The buffer object.
 * @param idx The index of the stream.
 * @return int The height of the stream.
 */
int scv_buffer_get_stream_height(SCVBuffer buf, int idx);

/**
 * @brief Gets the depth of a stream within a buffer.
 * 
 * @param buf The buffer object.
 * @param idx The index of the stream.
 * @return int The depth of the stream.
 */
int scv_buffer_get_stream_depth(SCVBuffer buf, int idx);

/**
 * @brief Gets the data pointer of a stream within a buffer.
 * 
 * @param buf The buffer object.
 * @param idx The index of the stream.
 * @return void* A pointer to the data buffer of the stream.
 */
void* scv_buffer_get_stream_data_ptr(SCVBuffer buf, int idx);

/**
 * @brief Frees a buffer once access is no longer needed.
 * 
 * @param buf The buffer object.
 */
void scv_buffer_free(SCVBuffer buf);


#ifdef __cplusplus
}
#endif