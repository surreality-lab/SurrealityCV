#if UNITY_EDITOR && (UNITY_VISIONOS || UNITY_IOS)
using System.IO;
using System.Linq;
using UnityEditor;
using UnityEditor.Callbacks;
using UnityEditor.iOS.Xcode;
using UnityEngine;

namespace SurrealityCV.Editor
{
    public class SurrealityCVPostBuild
    {
        [PostProcessBuild(999)]
        public static void OnPostprocessBuild(BuildTarget target, string path)
        {
            SurrealityCVSettings userSettings = SurrealityCVSettings.GetOrCreate();
            if (target == BuildTarget.VisionOS)
            {

                // Load the built Xcode project
                string projectPath = PBXProject.GetPBXProjectPath(path);
                // haha legacy issues, easily fixed with a replace
                projectPath = projectPath.Replace("Unity-iPhone.xcodeproj", "Unity-VisionOS.xcodeproj");
                var proj = new PBXProject();
                proj.ReadFromFile(projectPath);

                string mainTarget = proj.GetUnityMainTargetGuid();
                string frameworkTarget = proj.GetUnityFrameworkTargetGuid();

                // We copy Enterprise.license into the project
                string srcLicenseRel = AssetDatabase.GetAssetPath(userSettings.EnterpriseLicense);
                string srcLicense = Path.GetFullPath(srcLicenseRel);
                string dstLicenseRel = "Enterprise.license";
                string dstLicenseAbs = Path.Combine(path, dstLicenseRel);
                FileUtil.ReplaceFile(srcLicense, dstLicenseAbs);
                string licenseGuid = proj.AddFile(dstLicenseRel, dstLicenseRel);
                proj.AddFileToBuild(mainTarget, licenseGuid);

                // Link UnityFramework against system zlib
                proj.AddBuildProperty(frameworkTarget, "OTHER_LDFLAGS", "-lz");

                // Copy the entitlements file
                string entitlementsAssetPath = AssetDatabase
                    .FindAssets("SurrealityCV")
                    .Select(AssetDatabase.GUIDToAssetPath)
                    .FirstOrDefault(p => p.EndsWith(".entitlements"));
                if (!string.IsNullOrEmpty(entitlementsAssetPath))
                {
                    string srcEntitlementsAbs = Path.GetFullPath(entitlementsAssetPath);
                    string dstEntitlementsRel = "SurrealityCV.entitlements";
                    string dstEntitlementsAbs = Path.Combine(path, dstEntitlementsRel);
                    FileUtil.ReplaceFile(srcEntitlementsAbs, dstEntitlementsAbs);
                    proj.AddFile(dstEntitlementsRel, dstEntitlementsRel);

                    proj.SetBuildProperty(mainTarget, "CODE_SIGN_ENTITLEMENTS", dstEntitlementsAbs);
                }
                else
                {
                    // This should never happen
                    Debug.LogWarning(
                        "[SurrealityCV] SurrealityCV.entitlements not found; skipping entitlements setup.");
                }
                
                // Edit the Info.plist file with the usage description
                string infoPlistPath = Path.Combine(path, "Info.plist");
                PlistDocument plist = new PlistDocument();
                plist.ReadFromFile(infoPlistPath);
                
                PlistElementDict rootDict = plist.root;
                // Sooo in visionOS 26 the plist key changed, so we're just going to set both
                // Xcode might scream a little bit about deprecated keys buuut
                if (!rootDict.values.ContainsKey("NSMainCameraUsageDescription"))
                {
                    rootDict.SetString("NSMainCameraUsageDescription", userSettings.UsageDescription);
                }

                if (!rootDict.values.ContainsKey("NSEnterpriseMCAMUsageDescription"))
                {
                    rootDict.SetString("NSEnterpriseMCAMUsageDescription", userSettings.UsageDescription);
                }
                // Write the plist back
                plist.WriteToFile(infoPlistPath);
                
                // Write the PBX project back
                proj.WriteToFile(projectPath);
            }
        }
    }
}

#endif