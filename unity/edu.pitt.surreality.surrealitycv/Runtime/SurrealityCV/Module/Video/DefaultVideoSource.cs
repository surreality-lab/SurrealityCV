using System;

namespace SurrealityCV.Module.Video
{
    public class DefaultVideoSource : Module
    {
        public DefaultVideoSource()
        {
            if (!Module.IsModuleAvailable("DefaultVideoSource"))
            {
                throw new NotImplementedException("Module unsupported");
            }
            
            Create("DefaultVideoSource", "{}");
        }
    }
}