using System;
using System.Runtime.InteropServices;
using UnityEngine;

namespace SurrealityCV.Modules.Sink
{
    /// <summary>
    /// A module that returns data to Unity in the form of a callback with a buffer.
    /// </summary>
    abstract class BufferCallbackSink : Module
    {
        [Serializable]
        private struct BufferCallbackSinkConfig
        {
            public ulong cb_ptr;
        }

        private delegate void UnmanagedCallback(IntPtr bPtr);

        /// <summary>
        /// A delegate for the callback that will return the buffer to Unity.
        /// </summary>
        /// <param name="buffer">The buffer returned from unmanaged code.</param>
        public delegate void BufferCallback(Buffer buffer);
        private readonly BufferCallback callback;

        /// <summary>
        /// Creates a new BufferCallbackSink module
        /// </summary>
        /// <param name="callback">The callback function to call when data becomes available</param>
        /// <exception cref="NotImplementedException">The module is not supported on this platform.</exception>
        public BufferCallbackSink(string moduleName, BufferCallback callback)
        {
            if (!Module.IsModuleAvailable(moduleName))
            {
                throw new NotImplementedException("Module unsupported");
            }

            this.callback = callback;

            // Get the pointer to the unmanaged callback
            IntPtr cbPtr = Marshal.GetFunctionPointerForDelegate<UnmanagedCallback>(CallbackHandler);
            // Create the config
            BufferCallbackSinkConfig cfg;
            cfg.cb_ptr = (ulong)cbPtr.ToInt64();
            string jsonConfig = JsonUtility.ToJson(cfg);
            // Create the module
            Create(moduleName, jsonConfig);
        }

        private void CallbackHandler(IntPtr bPtr)
        {
            callback?.Invoke(new Buffer(bPtr));
        }
    }

    /// <summary>
    /// A BufferCallbackSink that supplies frames.
    /// </summary>
    class FrameBufferCallbackSink : BufferCallbackSink
    {
        public FrameBufferCallbackSink(BufferCallback callback) : base("FrameBufferCallbackSink", callback) { }
    }
}