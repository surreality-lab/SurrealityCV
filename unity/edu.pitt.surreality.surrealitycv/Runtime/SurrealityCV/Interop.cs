using System;
using System.Runtime.InteropServices;
using System.Text;

namespace SurrealityCV
{

    /// <summary>
    /// Interop functions that call into the unmanaged SurrealityCV C++ code.
    /// </summary>
    public static class Interop
    {
        #if (UNITY_STANDALONE_OSX || UNITY_EDITOR_OSX)
        private const string LibName = "libSurrealityCV.dylib";
        #elif UNITY_VISIONOS
        private const string LibName = "__Internal";
        #elif UNITY_ANDROID && !UNITY_EDITOR
        private const string LibName = "SurrealityCV";
        #else
        private const string LibName = "__Internal";
        #endif

        #region Types
        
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

        #endregion
        
        #region Module Discovery
        
        /// <summary>
        /// Gets the number of available modules. Usually followed by a call to `getModuleName`.
        /// </summary>
        /// <returns>The number of available modules.</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int scv_get_num_available_modules();

        /// <summary>
        /// Gets the name of the module at the supplied index.
        /// </summary>
        /// <param name="idx">The index of the module name to get </param>
        /// <param name="str">A pointer to a buffer where the name will be copied to, or nullptr for getting the length</param>
        /// <param name="len">A pointer to an int representing the length of the string/the size of the buffer</param>
        /// <returns>true for success, false for error (usually buffer too small or invalid index)</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        [return: MarshalAs(UnmanagedType.I1)]
        public static extern bool scv_get_module_name(int idx, StringBuilder str, ref int len);

        #endregion
        
        #region Pipeline Lifecycle
        
        /// <summary>
        /// Create a new, blank Pipeline object.
        /// </summary>
        /// <returns>A handle to this Pipeline object.</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern uint scv_create_pipeline();

        /// <summary>
        /// Destroys a Pipeline object (by setting it to `nullptr` in the vector)
        /// </summary>
        /// <param name="plHandle">A handle to a Pipeline object</param>
        /// <returns>true if pipeline was successfully removed, false if the pipeline could not be destroyed</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        [return: MarshalAs(UnmanagedType.I1)]
        public static extern bool scv_destroy_pipeline(uint plHandle);

        #endregion
        
        #region Module Lifecycle
        
        /// <summary>
        /// Create a new Module object.
        /// </summary>
        /// <param name="moduleName">The name of the module to create</param>
        /// <param name="jsonConfig">The JSON config for the module (if applicable)</param>
        /// <returns>A handle to the newly created Module</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        public static extern uint scv_create_module(
            [MarshalAs(UnmanagedType.LPStr)] string moduleName, 
            [MarshalAs(UnmanagedType.LPStr)] string jsonConfig
            );

        /// <summary>
        /// Destroys a Module object by setting it to nullptr in the vector
        /// </summary>
        /// <param name="modHandle">A handle to the module</param>
        /// <returns>true if successfully destroyed, false if error</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        [return: MarshalAs(UnmanagedType.I1)]
        public static extern bool scv_destroy_module(uint modHandle);

        #endregion

        #region Pipeline Composition
        
        /// <summary>
        /// Adds a module to a pipeline (assuming both preallocated)
        /// </summary>
        /// <param name="moduleHandle">A handle to the module</param>
        /// <param name="plHandle">A handle to the pipeline</param>
        /// <returns>true if success, false if error</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        [return: MarshalAs(UnmanagedType.I1)]
        public static extern bool scv_add_module_to_pipeline(uint moduleHandle, uint plHandle);

        #endregion

        #region Pipeline Execution
        
        /// <summary>
        /// Runs a pipeline synchronously (indefinitely). Should only ever be used for testing.
        /// </summary>
        /// <param name="plHandle">A handle to a pipeline</param>
        /// <returns>Will only ever return false because infinite loop to return true</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        [return: MarshalAs(UnmanagedType.I1)]
        public static extern bool scv_pipeline_run_sync(uint plHandle);

        /// <summary>
        /// Starts a new thread for this pipeline to run.
        /// </summary>
        /// <param name="plHandle">A handle to a pipeline</param>
        /// <returns>false if invalid handle</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        [return: MarshalAs(UnmanagedType.I1)]
        public static extern bool scv_pipeline_async_start(uint plHandle);

        /// <summary>
        /// Thread-safe check whether the pipeline is running or not.
        /// </summary>
        /// <param name="plHandle">A handle to the piepline</param>
        /// <returns>true if the pipeline is running, false if the pipeline is not running or handle is invalid</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        [return: MarshalAs(UnmanagedType.I1)]
        public static extern bool scv_pipeline_async_is_running(uint plHandle);

        /// <summary>
        /// Requests for a pipeline to stop async execution.
        /// </summary>
        /// <param name="plHandle">A handle to the pipeline</param>
        /// <returns>true if stop signal was successfully sent, false if handle invalid</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        [return: MarshalAs(UnmanagedType.I1)]
        public static extern bool scv_pipeline_async_stop(uint plHandle);

        /// <summary>
        /// Thread-safe check for a pipeline error while running async.
        /// </summary>
        /// <param name="plHandle">A handle to the pipeline</param>
        /// <returns>-3 for invalid handle, -2 for initialization error, -1 for no error, otherwise the index of the errored module</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int scv_pipeline_async_error(uint plHandle);

        /// <summary>
        /// Converts an async pipeline to a sync pipeline (or otherwise waits for pipeline to exit).
        /// </summary>
        /// <param name="plHandle">A handle to the pipeline</param>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void scv_pipeline_async_wait(uint plHandle);

        #endregion
        
        #region Buffer API
        
        /// <summary>
        /// Gets the number of streams in a buffer object.
        /// </summary>
        /// <param name="buf">The buffer object</param>
        /// <returns>The number of streams in the buffer.</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int scv_buffer_get_n_streams(IntPtr buf);

        /// <summary>
        /// Gets the type of a stream within a buffer.
        /// </summary>
        /// <param name="buf">The buffer object.</param>
        /// <param name="idx">The index of the stream.</param>
        /// <returns>The type of the stream.</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern BufferStreamType scv_buffer_get_stream_type(IntPtr buf, int idx);

        /// <summary>
        /// Gets the width of a stream within a buffer.
        /// </summary>
        /// <param name="buf">The buffer object.</param>
        /// <param name="idx">The index of the stream.</param>
        /// <returns>The width of the stream.</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int scv_buffer_get_stream_width(IntPtr buf, int idx);


        /// <summary>
        /// Gets the height of a stream within a buffer.
        /// </summary>
        /// <param name="buf">The buffer object.</param>
        /// <param name="idx">The index of the stream.</param>
        /// <returns>The height of the stream.</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int scv_buffer_get_stream_height(IntPtr buf, int idx);

        /// <summary>
        /// Gets the depth of a stream within a buffer.
        /// </summary>
        /// <param name="buf">The buffer object.</param>
        /// <param name="idx">The index of the stream.</param>
        /// <returns>The depth of the stream.</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int scv_buffer_get_stream_depth(IntPtr buf, int idx);

        /// <summary>
        /// Gets the data pointer of a stream within a buffer.
        /// </summary>
        /// <param name="buf">The buffer object.</param>
        /// <param name="idx">The index of the stream.</param>
        /// <returns>A pointer to the data buffer of the stream.</returns>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr scv_buffer_get_stream_data_ptr(IntPtr buf, int idx);

        /// <summary>
        /// Frees a buffer once access is no longer needed.
        /// </summary>
        /// <param name="buf">The buffer object.</param>
        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void scv_buffer_free(IntPtr buf);
        
        #endregion
    }
}