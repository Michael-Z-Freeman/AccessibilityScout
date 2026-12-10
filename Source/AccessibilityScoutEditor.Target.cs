using UnrealBuildTool;

public class AccessibilityScoutEditorTarget : TargetRules
{
    public AccessibilityScoutEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("AccessibilityScout");
    }
}
