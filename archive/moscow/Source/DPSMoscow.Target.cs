using UnrealBuildTool;
public class DPSMoscowTarget : TargetRules
{
    public DPSMoscowTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("DPSCore");
    }
}
