#if UNITY_EDITOR
using UnityEditor;
using UnityEngine;

namespace SurrealityCV.Editor
{
    public class SurrealityCVSettings : ScriptableObject
    {
        const string AssetPath = "Assets/Settings/SurrealityCVSettings.asset";

        [SerializeField] private string m_UsageDescription = "Camera usage is required for computer vision applications.";
        [SerializeField] private DefaultAsset m_EnterpriseLicense;
        
        public string UsageDescription => m_UsageDescription;
        public DefaultAsset EnterpriseLicense => m_EnterpriseLicense;

        public static SurrealityCVSettings GetOrCreate()
        {
            // Typical package settings singleton pattern
            var settings = AssetDatabase.LoadAssetAtPath<SurrealityCVSettings>(AssetPath);
            if (settings != null) return settings;
            // Initialize if not created
            settings = CreateInstance<SurrealityCVSettings>();
            AssetDatabase.CreateAsset(settings, AssetPath);
            AssetDatabase.SaveAssets();
            return settings;
        }
    
        internal static SerializedObject GetSerializedObject() => new (GetOrCreate());
    }
    
    internal static class SurrealityCVSettingsEditor
    {
        [SettingsProvider]
        public static SettingsProvider CreateSurrealityCvSettingsProvider()
        {
            return new SettingsProvider("Project/SurrealityCV", SettingsScope.Project)
            {
                label = "SurrealityCV",
                guiHandler = _ =>
                {
                    SerializedObject serializedObject = SurrealityCVSettings.GetSerializedObject();
                    
                    EditorGUILayout.Space(6);
                    EditorGUILayout.BeginVertical("box");
                    EditorGUILayout.LabelField(
                        new GUIContent("Camera Usage Description",
                            "Used by some platforms. The text shown when the app requests camera access."),
                        EditorStyles.boldLabel);
                    EditorGUI.indentLevel++;
                    EditorGUILayout.PropertyField(
                        serializedObject.FindProperty("m_UsageDescription"),
                        GUIContent.none);
                    EditorGUI.indentLevel--;
                    EditorGUILayout.Space(4);
    
                    EditorGUILayout.LabelField("Apple Vision Pro Settings", EditorStyles.boldLabel);
                    EditorGUILayout.PropertyField(
                        serializedObject.FindProperty("m_EnterpriseLicense"),
                        new GUIContent("Enterprise License File",
                            "Select your Apple Vision Pro Enterprise.license asset."));
                    // Please forgive my spaghetti code, this is the first time I've used EditorGUILayout... - GH
                    if (EditorUserBuildSettings.activeBuildTarget == BuildTarget.VisionOS &&
                        serializedObject.FindProperty("m_EnterpriseLicense").objectReferenceValue == null
                       )
                    {
                        EditorGUILayout.Space();
                        EditorGUILayout.HelpBox(
                            "visionOS build target is active, but no Enterprise.license is assigned.\n" +
                            "Select your Enterprise.license file before building.",
                            MessageType.Warning
                        );
                    }
    
                    EditorGUILayout.EndVertical();
                    serializedObject.ApplyModifiedProperties();
                },
                keywords = new string[] { "SurrealityCV", "enterprise", "license"}
            };
        }
    }
}




#endif