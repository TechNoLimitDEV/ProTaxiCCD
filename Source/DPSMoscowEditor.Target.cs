using UnrealBuildTool;
public class DPSMoscowEditorTarget : TargetRules
{
    public DPSMoscowEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("DPSCore");
    }
}
