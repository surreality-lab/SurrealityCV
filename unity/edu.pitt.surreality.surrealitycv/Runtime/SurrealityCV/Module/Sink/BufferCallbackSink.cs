using System;
using System.Diagnostics.CodeAnalysis;
using System.Runtime.InteropServices;
using System.Threading;
using AOT;
using SurrealityCV.Util;
using UnityEngine;

namespace SurrealityCV.Module.Sink
{
    /// <summary>
    /// A module that returns data to Unity in the form of a callback with a buffer.
    ///
    /// Known issue: The callback is never unregistered, so make sure the pipeline is stopped before disposing the module.
    /// </summary>
    public abstract class BufferCallbackSink : Module, IDisposable
    {
        /// <summary>
        /// The config passed to the BufferCallbackSink constructor as JSON.
        /// </summary>
        [Serializable]
        [SuppressMessage("ReSharper", "InconsistentNaming")]
        private struct BufferCallbackSinkConfig
        {
            public ulong ctx;
            public ulong cb_ptr;
        }

        /// <summary>
        /// A delegate for the unmanaged callback which takes in a pointer to context (the BufferCallbackSink instance) and the buffer.
        /// </summary>
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void UnmanagedCallback(IntPtr ctx, IntPtr bPtr);

        /// <summary>
        /// A delegate for the callback that will return the buffer to Unity.
        /// </summary>
        /// <param name="buffer">The buffer returned from unmanaged code.</param>
        public delegate void BufferCallback(Buffer buffer);

        /// <summary>
        /// The managed callback that will be invoked by the unmanaged callback.
        /// </summary>
        private readonly BufferCallback _managedCallback;
        /// <summary>
        /// A GCHandle pointing to this object.
        /// </summary>
        private GCHandle _selfHandle;
        /// <summary>
        /// A pointer to the unmanaged callback so it's kept alive by GC
        /// </summary>
        private UnmanagedCallback _unmanagedCallback;

        /// <summary>
        /// Thunk called by native code. Wraps the raw pointer into a Buffer object and calls the managed callback. 
        /// I've learned that the proper term for this is a thunk! - GH
        /// </summary>
        /// <param name="ctx">The pointer to this instance of BufferCallbackSink</param>
        /// <param name="bPtr">The raw pointer passed from native code.</param>
        [MonoPInvokeCallback(typeof(UnmanagedCallback))]
        private static void CallbackThunk(IntPtr ctx, IntPtr bPtr)
        {
            var handle =  GCHandle.FromIntPtr(ctx);
            var self = handle.Target as BufferCallbackSink;
            // Avoid trying to dereference a nullptr
            if (bPtr == IntPtr.Zero) return;
            // Create the buffer
            var buffer = new Buffer(bPtr);
            // Enqueue the managed callback to run on the main thread and dispose after the callback
            Dispatcher.Enqueue(() =>
            {
                self?._managedCallback?.Invoke(buffer);
                buffer.Dispose();
            });
        }
        
        /// <summary>
        /// Creates a new BufferCallbackSink module
        /// </summary>
        /// <param name="moduleName">The name of the specific BufferCallbackSink module to create.</param>
        /// <param name="callback">The callback function to call when data becomes available. BUFFER MUST BE DISPOSED AT THE END.</param>
        /// <exception cref="NotImplementedException">The module is not supported on this platform.</exception>
        protected BufferCallbackSink(string moduleName, BufferCallback callback)
        {
            if (!Module.IsModuleAvailable(moduleName))
                throw new NotImplementedException("Module unsupported on this platform.");

            _managedCallback = callback ?? throw new ArgumentNullException(nameof(callback));
            
            // Get a handle to this instance
            _selfHandle = GCHandle.Alloc(this, GCHandleType.Normal);
            // Cache the callback thunk
            _unmanagedCallback = CallbackThunk;

            try
            {
                IntPtr cbPtr = Marshal.GetFunctionPointerForDelegate(_unmanagedCallback);
                IntPtr ctxPtr = GCHandle.ToIntPtr(_selfHandle);
                // Sneaky method of getting a function pointer into JSON (safe? maybe. works? yes.)
                var cfg = new BufferCallbackSinkConfig
                {
                    ctx = (ulong)ctxPtr.ToInt64(),
                    cb_ptr = (ulong)cbPtr.ToInt64()
                };
                var jsonConfig = JsonUtility.ToJson(cfg);

                Create(moduleName, jsonConfig);
            }
            catch
            {
                // Avoid a memory leak in the case of an exception (if cb allocated, deallocate)
                if (_selfHandle.IsAllocated) _selfHandle.Free();
                throw;
            }
        }

        #region IDisposable Support

        /// <summary>
        /// Integer for thread-safe dispose. 0 is false, 1 is true
        /// </summary>
        private int disposed;

        ~BufferCallbackSink()
        {
            Dispose(false);
        }

        public new void Dispose()
        {
            Dispose(true);
            GC.SuppressFinalize(this);
        }

        private void Dispose(bool disposing)
        {
            if (Interlocked.Exchange(ref disposed, 1) != 0) return;

            if (disposing)
            {
                base.Dispose();
            }

            if (_selfHandle.IsAllocated)
                _selfHandle.Free();
        }

        #endregion
    }

    /// <summary>
    /// A BufferCallbackSink that supplies frames.
    /// </summary>
    public class FrameBufferCallbackSink : BufferCallbackSink
    {
        public FrameBufferCallbackSink(BufferCallback callback) : base("FrameBufferCallbackSink", callback) { }
    }

    public class Poses3dCallbackSink : BufferCallbackSink
    {
        public Poses3dCallbackSink(BufferCallback callback) : base("Poses3DCallbackSink", callback) { }
    }
}