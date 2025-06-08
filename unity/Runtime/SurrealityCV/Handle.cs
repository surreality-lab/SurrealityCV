namespace SurrealityCV
{
    /// <summary>
    /// A handle on a pipeline or module. Provides some
    /// nice error detection features over raw `uint`.
    /// </summary>
    public class Handle
    {
        /// <summary>
        /// A type a handle can be
        /// </summary>
        public enum HandleType
        {
            ERROR,
            PIPELINE,
            MODULE
        }

        /// <summary>
        /// Different errors that a handle can encode
        /// </summary>
        public enum HandleError
        {
            INVALID_REFERENCE,
            VAL_TOO_LARGE,
            INVALID_MODULE_NAME
        }

        /// <summary>
        /// The maximum value for a handle because of the type stored in the first nybble.
        /// </summary>
        public const uint HANDLE_MAX = 0x0FFFFFFF;

        public readonly uint rawHandle;

        /// <summary>
        /// Create a new Handle to wrap a raw handle.
        /// </summary>
        /// <param name="rawHandle">The raw handle returned from unmanaged code</param>
        public Handle(uint rawHandle)
        {
            this.rawHandle = rawHandle;
        }

        /// <summary>
        /// Gets the type of the handle.
        /// </summary>
        /// <returns>The handle type</returns>
        public HandleType GetHandleType()
        {
            return (HandleType)(rawHandle >> 28);
        }

        /// <summary>
        /// Gets the error for the handle.
        /// </summary>
        /// <returns>The error, if applicable</returns>
        public HandleError? GetError()
        {
            if (GetHandleType() != HandleType.ERROR)
            {
                return null;
            }
            return (HandleError)(rawHandle & 0x0FFFFFFF);
        }
    }
}