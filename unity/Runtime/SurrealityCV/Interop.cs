using System;
using System.Runtime.InteropServices;
using System.Text;

/**
Running list of things that make me dislike C#:
1. Lack of preprocessor defines (why give me an #if when I can't #define????) 
2. Lack of typedefs (and even `using` at the namespace level doesn't work here!)
3. Default marshalling strings as BStr (legacy COM code persists...)
4. XML comments, like???
5. Ugly #if directive formatting
6. NO UNIONS??? THIS IS A C-BASED LANGUAGE!!??
7. No 2D array JSON serialization. Time to reformat :(

- GH
*/

namespace SurrealityCV
{

    /// <summary>
    /// Interop functions that call into the unmanaged SurrealityCV C++ code.
    /// </summary>
    public class Interop
    {
        /// <summary>
        /// The different types a buffer stream object can have.
        /// </summary>
        public enum BufferStreamType
        {
            BYTE,
            FLOAT,
            INT,
            ERROR
        };

        /// <summary>
        /// Gets the number of available modules. Usually followed by a call to `getModuleName`.
        /// </summary>
        /// <returns>The number of available modules.</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern int scv_get_num_available_modules();

        /// <summary>
        /// Gets the name of the module at the supplied index.
        /// </summary>
        /// <param name="idx">The index of the module name to get </param>
        /// <param name="str">A pointer to a buffer where the name will be copied to, or nullptr for getting the length</param>
        /// <param name="len">A pointer to an int representing the length of the string/the size of the buffer</param>
        /// <returns>true for success, false for error (usually buffer too small or invalid index)</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern bool scv_get_module_name(int idx, StringBuilder str, ref int len);

        /// <summary>
        /// Create a new, blank Pipeline object.
        /// </summary>
        /// <returns>A handle to this Pipeline object.</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern uint scv_create_pipeline();

        /// <summary>
        /// Destroys a Pipeline object (by setting it to `nullptr` in the vector)
        /// </summary>
        /// <param name="pl_handle">A handle to a Pipeline object</param>
        /// <returns>true if pipeline was successfully removed, false if the pipeline could not be destroyed</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern bool scv_destroy_pipeline(uint pl_handle);

        /// <summary>
        /// Create a new Module object.
        /// </summary>
        /// <param name="module_name">The name of the module to create</param>
        /// <param name="json_config">The JSON config for the module (if applicable)</param>
        /// <returns>A handle to the newly created Module</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern uint scv_create_module([MarshalAs(UnmanagedType.LPStr)] string module_name, [MarshalAs(UnmanagedType.LPStr)] string json_config);

        /// <summary>
        /// Destroys a Module object by setting it to nullptr in the vector
        /// </summary>
        /// <param name="mod_handle">A handle to the module</param>
        /// <returns>true if successfully destroyed, false if error</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern bool scv_destroy_module(uint mod_handle);

        /// <summary>
        /// Adds a module to a pipeline (assuming both preallocated)
        /// </summary>
        /// <param name="module_handle">A handle to the module</param>
        /// <param name="pl_handle">A handle to the pipeline</param>
        /// <returns>true if success, false if error</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern bool scv_add_module_to_pipeline(uint module_handle, uint pl_handle);

        /// <summary>
        /// Runs a pipeline synchronously (indefinitely). Should only ever be used for testing.
        /// </summary>
        /// <param name="pl_handle">A handle to a pipeline</param>
        /// <returns>Will only ever return false because infinite loop to return true</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern bool scv_pipeline_run_sync(uint pl_handle);

        /// <summary>
        /// Starts a new thread for this pipeline to run.
        /// </summary>
        /// <param name="pl_handle">A handle to a pipeline</param>
        /// <returns>false if invalid handle</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern bool scv_pipeline_async_start(uint pl_handle);

        /// <summary>
        /// Thread-safe check whether the pipeline is running or not.
        /// </summary>
        /// <param name="pl_handle">A handle to the piepline</param>
        /// <returns>true if the pipeline is running, false if the pipeline is not running or handle is invalid</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern bool scv_pipeline_async_is_running(uint pl_handle);

        /// <summary>
        /// Requests for a pipeline to stop async execution.
        /// </summary>
        /// <param name="pl_handle">A handle to the pipeline</param>
        /// <returns>true if stop signal was successfully sent, false if handle invalid</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern bool scv_pipeline_async_stop(uint pl_handle);

        /// <summary>
        /// Thread-safe check for a pipeline error while running async.
        /// </summary>
        /// <param name="pl_handle">A handle to the pipeline</param>
        /// <returns>-3 for invalid handle, -2 for initialization error, -1 for no error, otherwise the index of the errored module</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern int scv_pipeline_async_error(uint pl_handle);

        /// <summary>
        /// Converts an async pipeline to a sync pipeline (or otherwise waits for pipeline to exit).
        /// </summary>
        /// <param name="pl_handle">A handle to the pipeline</param>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern void scv_pipeline_async_wait(uint pl_handle);

        /// <summary>
        /// Gets the number of streams in a buffer object.
        /// </summary>
        /// <param name="buf">The buffer object</param>
        /// <returns>The number of streams in the buffer.</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern int scv_buffer_get_n_streams(IntPtr buf);

        /// <summary>
        /// Gets the type of a stream within a buffer.
        /// </summary>
        /// <param name="buf">The buffer object.</param>
        /// <param name="idx">The index of the stream.</param>
        /// <returns>The type of the stream.</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern BufferStreamType scv_buffer_get_stream_type(IntPtr buf, int idx);

        /// <summary>
        /// Gets the width of a stream within a buffer.
        /// </summary>
        /// <param name="buf">The buffer object.</param>
        /// <param name="idx">The index of the stream.</param>
        /// <returns>The width of the stream.</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern int scv_buffer_get_stream_width(IntPtr buf, int idx);


        /// <summary>
        /// Gets the height of a stream within a buffer.
        /// </summary>
        /// <param name="buf">The buffer object.</param>
        /// <param name="idx">The index of the stream.</param>
        /// <returns>The height of the stream.</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern int scv_buffer_get_stream_height(IntPtr buf, int idx);

        /// <summary>
        /// Gets the depth of a stream within a buffer.
        /// </summary>
        /// <param name="buf">The buffer object.</param>
        /// <param name="idx">The index of the stream.</param>
        /// <returns>The depth of the stream.</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern int scv_buffer_get_stream_depth(IntPtr buf, int idx);

        /// <summary>
        /// Gets the data pointer of a stream within a buffer.
        /// </summary>
        /// <param name="buf">The buffer object.</param>
        /// <param name="idx">The index of the stream.</param>
        /// <returns>A pointer to the data buffer of the stream.</returns>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern IntPtr scv_buffer_get_stream_data_ptr(IntPtr buf, int idx);

        /// <summary>
        /// Frees a buffer once access is no longer needed.
        /// </summary>
        /// <param name="buf">The buffer object.</param>
#if (UNITY_EDITOR_OSX || UNITY_STANDALONE_OSX)
        [DllImport("libSurrealityCV.dylib")]
#elif UNITY_VISIONOS
        [DllImport("__Internal")]
#endif
        public static extern void scv_buffer_free(IntPtr buf);
    }
}