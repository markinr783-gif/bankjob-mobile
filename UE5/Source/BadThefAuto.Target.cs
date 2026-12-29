using UnrealBuildTool;

public class BadThefAutoTarget : TargetRules
{
    public BadThefAutoTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_1;
        ExtraModuleNames.Add("BadThefAuto");
    }
}
