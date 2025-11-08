#pragma once
#include <SurrealityCV/pipeline.hpp>
#include <SurrealityCV/module/modules.hpp>
#include <memory>
#include <mutex>
#include <vector>

// A common thread you'll see in my code is distrust. Maybe I have trust issues, maybe I've just written too many
// applications that dealt with arbitrary user input. I don't trust that the managed code will properly manage the
// lifetime of the unmanaged objects, so mem management is handled by this singleton (with a bunch of shared_ptrs).
// This way, the managed code doesn't accidentally deallocate a module while it's still in a pipeline or some other chicanery.
// Would it be more efficient to use raw pointers? Absolutely. Does it really matter in terms of performance? Probably not
// because reference counting is probably going to add one instruction per module. Another benefit of this setup is not
// necessarily *requiring* users to interface with this library using C. If you were working in Swift, let's say, 
// you would probably want the fancy RAII functionality that shared_ptrs provide (since it has C++ support). If someone
// wants to implement a different Module::create method that produces a raw pointer (or a unique pointer that we
// can release, just for that extra C++ pizzazz), please open a PR. - GH

#if SUR_PLATFORM_HOLOLENS
#pragma push_macro("ERROR")
#undef ERROR
#endif
namespace scv {
namespace capi {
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
     * @brief The type of an SCVHandle. Used to verify references from the C API.
     * 
     */
    enum SCVHandleType {
        ERROR,
        PIPELINE,
        MODULE,

        // See https://stackoverflow.com/questions/14989274/is-it-possible-to-determine-the-number-of-elements-of-a-c-enum-class - GH
        HANDLE_COUNT
    };

    /**
     * @brief An error that can be returned from the C API. Since the error type is `0x0`, you can just cast this to a `SCVHandleType` and return it.
     * 
     */
    enum SCVErrorType {
        INVALID_REFERENCE,
        VAL_TOO_LARGE,
        INVALID_MODULE_NAME,
        ERROR_COUNT
    };

    class CAPISingleton {
        private:
            CAPISingleton() = default;

            std::vector<std::shared_ptr<scv::Pipeline>> pipelines_;
            std::vector<std::shared_ptr<scv::Module>> modules_;

            /**
             * @brief Finds the index of the first `nullptr` entry in a vector.
             * 
             * @tparam T The type of the vector.
             * @param vec The vector to search.
             * @return unsigned int The index or `HANDLE_MAX` if none.
             */
            template<typename T>
            static unsigned int freeIndex(const std::vector<T>& vec);

            /**
             * @brief Helper function to create a handle from a `SCVHandleType` and a value.
             * 
             * @param type The type of the handle
             * @param value The value stored in the handle
             * @return SCVHandle The constructed handle
             */
            static SCVHandle createHandle(SCVHandleType type, unsigned int value);

            /**
             * @brief Gets the type of a handle. 
             * 
             * @param handle The handle to get the type of
             * @return SCVHandleType The type of this handle
             */
            static SCVHandleType handleType(SCVHandle handle);

            /**
             * @brief Extracts the value from a handle via bitshifts.
             * 
             * @param handle The handle to get the value of
             * @return unsigned int The value of the handle
             */
            static unsigned int extractHandleValue(SCVHandle handle);
        public:
            CAPISingleton(const CAPISingleton&) = delete;
            CAPISingleton& operator=(const CAPISingleton&) = delete;

            /**
             * @brief Gets the pointer to the CAPI singleton that handles resource management.
             * 
             * @return CAPISingleton* A pointer to the singleton instance.
             */
            static CAPISingleton& getInstance();

            /**
             * @brief Create a new, blank Pipeline object.
             * 
             * @return SCVHandle A handle to this Pipeline object.
             */
            SCVHandle createPipeline();
            /**
             * @brief Destroys a Pipeline object (by setting it to `nullptr` in the vector)
             * 
             * @param pl_handle A handle to a Pipeline object
             * @return true Successfully removed Pipeline
             * @return false Could not destroy Pipeline
             */
            bool destroyPipeline(SCVHandle pl_handle);


            /**
             * @brief Gets the number of available modules. Usually followed by a call to `getModuleName`.
             * 
             * @return int The number of available modules.
             */
            static int getNumAvailableModules();

            /**
             * @brief Gets the name of the module at the supplied index.
             * 
             * @param idx The index of the module name to get 
             * @param str A pointer to a buffer where the name will be copied to, or nullptr for getting the length
             * @param len A pointer to an int representing the length of the string/the size of the buffer
             * @return true Success
             * @return false Error (usually buffer too small or invalid index)
             */
            static bool getModuleName(int idx, char* str, int* len);

            /**
             * @brief Create a new Module object.
             * 
             * @param module_name The name of the module to create
             * @param json_config The JSON config for the module (if applicable)
             * @return SCVHandle A handle to the newly created Module
             */
            SCVHandle createModule(const std::string& module_name, const std::string& json_config);
            /**
             * @brief Destroys a Module object by setting it to nullptr in the vector
             * 
             * @param mod_handle A handle to the module
             * @return true The module was successfully destroyed
             * @return false The module could not be destroyed
             */
            bool destroyModule(SCVHandle mod_handle);

            /**
             * @brief Adds a module to a pipeline (assuming both preallocated)
             * 
             * @param mod_handle A handle to the module
             * @param pl_handle A handle to the pipeline
             * @return true The module was added successfully
             * @return false The module could not be added
             */
            bool addModuleToPipeline(SCVHandle mod_handle, SCVHandle pl_handle) const;

            /**
             * @brief Runs a pipeline synchronously (indefinitely). Should only ever be used for testing.
             * 
             * @param pl_handle A handle to a pipeline
             * @return true Successfully ran (will never happen because the function loops forever)
             * @return false Encountered an error
             */
            bool pipelineRunSync(SCVHandle pl_handle) const;

            /**
             * @brief Starts a new thread for this pipeline to run.
             * 
             * @param pl_handle A handle to a pipeline
             * @return true Start signal sent to pipeline
             * @return false Invalid handle
             */
            bool pipelineAsyncStart(SCVHandle pl_handle) const;

            /**
             * @brief Thread-safe check whether the pipeline is running or not.
             * 
             * @param pl_handle A handle to the piepline
             * @return true The pipeline is running
             * @return false The pipeline is not running or invalid handle
             */
            bool pipelineAsyncIsRunning(SCVHandle pl_handle) const;

            /**
             * @brief Requests for a pipeline to stop async execution.
             * 
             * @param pl_handle A handle to the pipeline
             * @return true Stop signal successfully sent
             * @return false Invalid handle
             */
            bool pipelineAsyncStop(SCVHandle pl_handle) const;

            /**
             * @brief Thread-safe check for a pipeline error while running async.
             * 
             * @param pl_handle A handle to the pipeline
             * @return int -3 for invalid handle, -2 for initialization error, -1 for no error, otherwise the index of the errored module
             */
            int pipelineAsyncError(SCVHandle pl_handle) const;

            /**
             * @brief Converts an async pipeline to a sync pipeline (or otherwise waits for pipeline to exit).
             * 
             * @param pl_handle A handle to the pipeline
             */
            void pipelineAsyncWait(SCVHandle pl_handle) const;
    };
}
}

#if SUR_PLATFORM_HOLOLENS
#pragma pop_macro("ERROR")
#endif