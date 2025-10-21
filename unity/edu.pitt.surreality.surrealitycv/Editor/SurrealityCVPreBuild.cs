#if UNITY_EDITOR
using UnityEditor;
using UnityEditor.Build;
using UnityEditor.Build.Reporting;

namespace SurrealityCV.Editor
{
    public class SurrealityCVPreBuild : IPreprocessBuildWithReport
    {
        public int callbackOrder => 0;

        public void OnPreprocessBuild(BuildReport report)
        {
            SurrealityCVSettings userSettings = SurrealityCVSettings.GetOrCreate();
            
            if (report.summary.platform == BuildTarget.VisionOS)
            {
                if (userSettings.EnterpriseLicense == null)
                {
                    throw new BuildFailedException($"[SurrealityCV] Please set Enterprise.license in Player Settings -> SurrealityCV before building.");                
                }

                if (string.IsNullOrEmpty(userSettings.UsageDescription))
                {
                    throw new BuildFailedException($"[SurrealityCV] Please set a camera usage description in Player Settings -> SurrealityCV before building.");
                }
            }
        }
    }
}

#endif