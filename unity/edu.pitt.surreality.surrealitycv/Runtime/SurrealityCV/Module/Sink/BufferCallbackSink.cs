using System;
using System.Diagnostics.CodeAnalysis;
using System.Runtime.InteropServices;
using System.Threading;
using UnityEngine;

namespace SurrealityCV.Module.Sink
{
    /// <summary>
    /// A module that returns data to Unity in the form of a callback with a buffer.
    /// </summary>
    public abstract class BufferCallbackSink : Module, IDisposable
    {
        [Serializable]
        [SuppressMessage("ReSharper", "InconsistentNaming")]
        private struct BufferCallbackSinkConfig
        {
            public ulong cb_ptr;
        }

        /// <summary>
        /// A delegate for the unmanaged callback which takes in a pointer to the buffer.
        /// </summary>
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        private delegate void UnmanagedCallback(IntPtr bPtr);

        /// <summary>
        /// A delegate for the callback that will return the buffer to Unity.
        /// </summary>
        /// <param name="buffer">The buffer returned from unmanaged code.</param>
        public delegate void BufferCallback(Buffer buffer);


        private readonly BufferCallback managedCallback;

        /// <summary>
        /// A GCHandle that pins the delegate for the native side to call into. Freed in Dispose.
        /// </summary>
        private GCHandle unmanagedCbHandle;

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

            managedCallback = callback ?? throw new ArgumentNullException(nameof(callback));

            // Create and pin the delegate before passing to native code (prevents collection/moving)
            UnmanagedCallback unmanagedCallback1 = CallbackThunk;
            unmanagedCbHandle = GCHandle.Alloc(unmanagedCallback1, GCHandleType.Normal);

            try
            {
                IntPtr cbPtr = Marshal.GetFunctionPointerForDelegate(unmanagedCallback1);
                // Sneaky method of getting a function pointer into JSON (safe? maybe. works? yes.)
                var cfg = new BufferCallbackSinkConfig { cb_ptr = (ulong)cbPtr.ToInt64() };
                var jsonConfig = JsonUtility.ToJson(cfg);

                Create(moduleName, jsonConfig);
            }
            catch
            {
                // Avoid a memory leak in the case of an exception (if cb allocated, deallocate)
                if (unmanagedCbHandle.IsAllocated) unmanagedCbHandle.Free();
                throw;
            }
        }

        /// <summary>
        /// Thunk called by native code. Wraps the raw pointer into a Buffer object and calls the managed callback. 
        /// I've learned that the proper term for this is a thunk! - GH
        /// </summary>
        /// <param name="bPtr">The raw pointer passed from native code.</param>
        private void CallbackThunk(IntPtr bPtr)
        {
            // Avoid trying to dereference a nullptr
            if (bPtr == IntPtr.Zero) return;
            // Create the buffer
            var buffer = new Buffer(bPtr);
            // Invoke the managed callback
            managedCallback?.Invoke(buffer);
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

            if (unmanagedCbHandle.IsAllocated)
                unmanagedCbHandle.Free();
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