using System;
using System.Runtime.InteropServices;

namespace SurrealityCV
{
    /// <summary>
    /// Non-owning handle parser that extracts error and type information from an unmanaged handle.
    /// </summary>
    public readonly struct HandleInfo
    {
        /// <summary>
        /// The "type" of a handle.
        /// </summary>
        public enum Kind : uint
        {
            ERROR = 0u,
            PIPELINE = 1u,
            MODULE = 2u
        }

        /// <summary>
        /// Different errors that a handle can encode
        /// </summary>
        public enum HandleError : uint
        {
            INVALID_REFERENCE = 0u,
            VAL_TOO_LARGE = 1u,
            INVALID_MODULE_NAME = 2u
        }

        public const uint HandleMax = 0x0FFFFFFF;
        
        public uint Raw { get; }
        /// <summary>
        /// Creates a new HandleInfo object with the raw uint handle object.
        /// </summary>
        /// <param name="raw">The raw handle integer.</param>
        public HandleInfo(uint raw) => Raw = raw;

        /// <summary>
        /// Gets the type of the handle by extracting the first nybble (metadata)
        /// </summary>
        public Kind Type => (Kind)(Raw >> 28);
        /// <summary>
        /// Gets the value of this handle (removes the first nybble with metadata)
        /// </summary>
        public uint Value => Raw & HandleMax;
        
        /// <summary>
        /// Checks whether a handle is in an error state.
        /// </summary>
        public bool IsError => Type == Kind.ERROR;
        /// <summary>
        /// Gets the error encoded by the handle or null if the handle is not in an error state.
        /// </summary>
        public HandleError? Error => IsError ? (HandleError?)((uint)Raw & HandleMax) : null;
        
        public override string ToString() => 
            IsError ? $"ERROR:{Error}" : $"{Type}({Value})";
    }

    /// <summary>
    /// A SafeHandle that stores a 32-bit handle value and releases it reliably.
    /// </summary>
    public abstract class UIntSafeHandle : SafeHandle
    {
        protected UIntSafeHandle() : base(IntPtr.Zero, ownsHandle: true) { }

        /// <summary>
        /// Constructs a UIntSafeHandle from a uint value. Packs it into an IntPtr (>=32 bits) for compatibility.
        /// </summary>
        /// <param name="h">The handle from the </param>
        protected UIntSafeHandle(uint h) : base(IntPtr.Zero, ownsHandle: true)
        {
            var info = new HandleInfo(h);
            if (info.IsError)
                throw new InvalidOperationException($"Handle Error: {info.Error}");
            
            SetHandle(new IntPtr(unchecked((int)h)));
        }
        
        /// <summary>
        /// Get the UIntValue of the handle (extract from IntPtr).
        /// </summary>
        public uint UIntValue => unchecked((uint)handle.ToInt64());
        
        public override bool IsInvalid => handle == IntPtr.Zero;

        protected override bool ReleaseHandle()
        {
            if (IsInvalid) return true;
            try
            {
                Release(UIntValue);
            }
            finally
            {
                SetHandle(IntPtr.Zero); 
            }
            return true;
        }
        
        /// <summary>
        /// Each type of handle must implement this method to properly call the interop to release.
        /// </summary>
        /// <param name="h">The unmanaged handle to release</param>
        protected abstract void Release(uint h);

        /// <summary>
        /// Validates a uint handle to make sure that it is a certain kind.
        /// </summary>
        /// <param name="raw">The uint handle</param>
        /// <param name="expected">The expected handle kind</param>
        /// <returns>The uint unchanged if correct</returns>
        /// <exception cref="InvalidOperationException">The handle was the wrong kind</exception>
        protected static uint ValidateKind(uint raw, HandleInfo.Kind expected)
        {
            var info = new HandleInfo(raw);
            if (info.Type != expected)
                throw new InvalidOperationException($"Expected {expected} handle but got {info.Type}");
            return raw;
        }
    }

    public sealed class ModuleHandle : UIntSafeHandle
    {
        public ModuleHandle(uint raw) : base(ValidateKind(raw, HandleInfo.Kind.MODULE)) { }
        protected override void Release(uint h) => Interop.scv_destroy_module(h);
    }

    public sealed class PipelineHandle : UIntSafeHandle
    {
        public PipelineHandle(uint raw) : base(ValidateKind(raw, HandleInfo.Kind.PIPELINE)) { }
        protected override void Release(uint h) => Interop.scv_destroy_pipeline(h);
    }
}