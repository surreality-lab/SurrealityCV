// SCV_OPENXR_AVAILABLE is set by a versionDefine on SurrealityCV.Runtime.asmdef
// whenever com.unity.xr.openxr is installed.
#if SCV_OPENXR_AVAILABLE
using System;
using UnityEngine.XR.OpenXR.Features;

#if UNITY_EDITOR
using UnityEditor;
using UnityEditor.XR.OpenXR.Features;
#endif

namespace SurrealityCV.OpenXR
{
    /// <summary>
    /// Exposes the running OpenXR instance, session, and xrGetInstanceProcAddr
    /// pointer so a native module (QuestVideoSource) can call xrLocateSpace
    /// against Unity's session without linking its own loader.
    ///
    /// Enable this under Project Settings -> XR Plug-in Management -> OpenXR
    /// (Android tab) for Meta Quest builds.
    /// </summary>
#if UNITY_EDITOR
    [OpenXRFeature(
        UiName = "SurrealityCV Native Bridge",
        BuildTargetGroups = new[] { BuildTargetGroup.Android },
        Company = "Surreality Lab",
        Desc = "Exposes the running OpenXR handles to SurrealityCV's native modules.",
        DocumentationLink = "https://github.com/surreality-lab/SurrealityCV",
        OpenxrExtensionStrings = "XR_KHR_convert_timespec_time",
        Version = "1.0.0",
        FeatureId = FeatureId)]
#endif
    public class SurrealityCVOpenXRFeature : OpenXRFeature
    {
        public const string FeatureId = "edu.pitt.surreality.surrealitycv.openxr";

        /// <summary>Pointer to xrGetInstanceProcAddr bound to the running runtime.</summary>
        public static IntPtr GetInstanceProcAddr { get; private set; }

        /// <summary>Active XrInstance handle, or 0 if no session is running.</summary>
        public static ulong XrInstance { get; private set; }

        /// <summary>Active XrSession handle, or 0 if no session is running.</summary>
        public static ulong XrSession { get; private set; }

        /// <summary>True iff XrInstance, XrSession, and the proc-addr pointer are all live.</summary>
        public static bool IsReady =>
            GetInstanceProcAddr != IntPtr.Zero && XrInstance != 0UL && XrSession != 0UL;

        protected override IntPtr HookGetInstanceProcAddr(IntPtr func)
        {
            GetInstanceProcAddr = func;
            return func;
        }

        protected override bool OnInstanceCreate(ulong xrInstance)
        {
            XrInstance = xrInstance;
            return base.OnInstanceCreate(xrInstance);
        }

        protected override void OnInstanceDestroy(ulong xrInstance)
        {
            XrInstance = 0UL;
            base.OnInstanceDestroy(xrInstance);
        }

        protected override void OnSessionCreate(ulong xrSession)
        {
            XrSession = xrSession;
            base.OnSessionCreate(xrSession);
        }

        protected override void OnSessionDestroy(ulong xrSession)
        {
            XrSession = 0UL;
            base.OnSessionDestroy(xrSession);
        }
    }
}
#endif
