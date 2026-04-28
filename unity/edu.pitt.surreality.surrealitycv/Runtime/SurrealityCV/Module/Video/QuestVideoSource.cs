// Compiled when targeting Android with both com.unity.xr.openxr and Meta's
// Passthrough Camera SDK installed (the latter sets SCV_QUEST_PASSTHROUGH_AVAILABLE
// via the asmdef versionDefine on com.meta.xr.sdk.core).
#if UNITY_ANDROID && SCV_OPENXR_AVAILABLE && SCV_QUEST_PASSTHROUGH_AVAILABLE
using System;
using System.Diagnostics.CodeAnalysis;
using Meta.XR.PassthroughCamera;
using SurrealityCV.OpenXR;
using UnityEngine;

namespace SurrealityCV.Module.Video
{
    /// <summary>
    /// A Meta Quest 3 / 3S video source. Captures NV12 frames from the
    /// passthrough RGB camera (via NDK Camera2 in native) and reports each
    /// frame's pose in OpenXR's reference space.
    ///
    /// Requires:
    /// - com.unity.xr.openxr installed and the SurrealityCVOpenXRFeature enabled
    /// - com.meta.xr.sdk.core installed (Meta XR Core SDK)
    /// - horizonos.permission.HEADSET_CAMERA granted at runtime
    /// </summary>
    public class QuestVideoSource : Module
    {
        [Serializable]
        [SuppressMessage("ReSharper", "InconsistentNaming")]
        private struct QuestVideoSourceConfig
        {
            public int width;
            public int height;
            public string camera_id;
            public float[] intrinsics;
            public float[] camera_to_head_extrinsics;
            public long xr_instance;
            public long xr_session;
            public long xr_get_instance_proc_addr;
            public string tracking_origin;
        }

        /// <summary>Use the left passthrough camera with the Local tracking origin.</summary>
        public QuestVideoSource() : this(PassthroughCameraEye.Left, "local") { }

        /// <summary>
        /// Construct using one of Meta's passthrough eyes. Calls
        /// PassthroughCameraUtils to fetch the intrinsics + camera-to-head
        /// extrinsics + Camera2 device id, then hands them off to native.
        /// </summary>
        /// <param name="eye">Which passthrough eye to capture from.</param>
        /// <param name="trackingOrigin">"local" or "stage" — must match Unity's XR Origin.</param>
        public QuestVideoSource(PassthroughCameraEye eye, string trackingOrigin = "local")
        {
            if (!Module.IsModuleAvailable("QuestVideoSource"))
                throw new NotImplementedException("Module unsupported");

            if (!SurrealityCVOpenXRFeature.IsReady)
                throw new InvalidOperationException(
                    "SurrealityCVOpenXRFeature is not active. Enable it under " +
                    "Project Settings → XR Plug-in Management → OpenXR (Android tab).");

            // The three calls below match the Meta XR Core SDK's PassthroughCameraUtils
            // surface; if your installed SDK version uses different names, adjust here.
            PassthroughCameraIntrinsics intr = PassthroughCameraUtils.GetCameraIntrinsics(eye);
            string cameraId = PassthroughCameraUtils.GetCameraIdByEye(eye);
            if (!PassthroughCameraUtils.TryGetCameraPoseRelativeToHead(eye, out Pose cameraToHead))
                throw new InvalidOperationException(
                    "PassthroughCameraUtils could not return camera-to-head pose. " +
                    "Has the headset camera permission been granted?");

            Initialize(cameraId, intr.Resolution.x, intr.Resolution.y,
                       intr.FocalLength, intr.PrincipalPoint,
                       cameraToHead, trackingOrigin, /*convertToOpenXR=*/true);
        }

        /// <summary>
        /// Escape-hatch constructor: bypass PassthroughCameraUtils and supply
        /// the camera id, intrinsics, and camera-to-head pose yourself. Useful
        /// if Meta's SDK API drifts or you need a fixed calibration.
        /// </summary>
        /// <param name="cameraId">Camera2 id string (e.g. "50" on Quest 3).</param>
        /// <param name="width">Frame width in pixels.</param>
        /// <param name="height">Frame height in pixels.</param>
        /// <param name="focalLength">Pixel focal length (fx, fy).</param>
        /// <param name="principalPoint">Pixel principal point (cx, cy).</param>
        /// <param name="cameraToHead">Pose of the camera in head space.</param>
        /// <param name="trackingOrigin">"local" or "stage".</param>
        /// <param name="poseIsUnityCoords">
        /// If true, the supplied pose is converted from Unity's left-handed
        /// convention to OpenXR right-handed before being sent to native. Set
        /// false if your pose is already in OpenXR convention.
        /// </param>
        public QuestVideoSource(string cameraId, int width, int height,
                                Vector2 focalLength, Vector2 principalPoint,
                                Pose cameraToHead, string trackingOrigin = "local",
                                bool poseIsUnityCoords = true)
        {
            if (!Module.IsModuleAvailable("QuestVideoSource"))
                throw new NotImplementedException("Module unsupported");

            if (!SurrealityCVOpenXRFeature.IsReady)
                throw new InvalidOperationException(
                    "SurrealityCVOpenXRFeature is not active. Enable it under " +
                    "Project Settings → XR Plug-in Management → OpenXR (Android tab).");

            Initialize(cameraId, width, height, focalLength, principalPoint,
                       cameraToHead, trackingOrigin, poseIsUnityCoords);
        }

        private void Initialize(string cameraId, int width, int height,
                                Vector2 focalLength, Vector2 principalPoint,
                                Pose cameraToHead, string trackingOrigin,
                                bool convertToOpenXR)
        {
            float[] K = new float[]
            {
                focalLength.x, 0f,            principalPoint.x,
                0f,            focalLength.y, principalPoint.y,
                0f,            0f,            1f
            };

            Pose c2h = convertToOpenXR ? UnityPoseToOpenXR(cameraToHead) : cameraToHead;
            float[] E = PoseToRowMajor4x4(c2h);

            QuestVideoSourceConfig cfg = new QuestVideoSourceConfig
            {
                width = width,
                height = height,
                camera_id = cameraId,
                intrinsics = K,
                camera_to_head_extrinsics = E,
                xr_instance = unchecked((long)SurrealityCVOpenXRFeature.XrInstance),
                xr_session = unchecked((long)SurrealityCVOpenXRFeature.XrSession),
                xr_get_instance_proc_addr = SurrealityCVOpenXRFeature.GetInstanceProcAddr.ToInt64(),
                tracking_origin = trackingOrigin
            };

            Create("QuestVideoSource", JsonUtility.ToJson(cfg));
        }

        // Unity LH (+Z forward) → OpenXR RH (-Z forward): flip Z on position,
        // negate qx and qy on the quaternion.
        private static Pose UnityPoseToOpenXR(Pose p)
        {
            Vector3 pos = new Vector3(p.position.x, p.position.y, -p.position.z);
            Quaternion rot = new Quaternion(-p.rotation.x, -p.rotation.y, p.rotation.z, p.rotation.w);
            return new Pose(pos, rot);
        }

        private static float[] PoseToRowMajor4x4(Pose p)
        {
            Quaternion q = p.rotation;
            Vector3 t = p.position;
            float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
            float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
            float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
            return new float[]
            {
                1f - 2f * (yy + zz), 2f * (xy - wz),       2f * (xz + wy),       t.x,
                2f * (xy + wz),       1f - 2f * (xx + zz), 2f * (yz - wx),       t.y,
                2f * (xz - wy),       2f * (yz + wx),       1f - 2f * (xx + yy), t.z,
                0f,                   0f,                   0f,                   1f
            };
        }
    }
}
#endif
