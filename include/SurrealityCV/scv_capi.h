#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief A handle for a module that has been created.
 * 
 */
typedef void* ModuleHandle;

/**
 * @brief Creates a new module with configuration and returns its handle.
 * 
 * @param type The type of the module.
 * @param json_config The configuration for the module as a string of JSON.
 * @return ModuleHandle A handle for the created module or nullptr if module creation failed.
 */
ModuleHandle scv_create_module(const char* type, const char* json_config);

/**
 * @brief Deallocates a created module.
 * 
 * @param module The handle of the module to destroy.
 */
void scv_destroy_module(ModuleHandle module);


#ifdef __cplusplus
}
#endif