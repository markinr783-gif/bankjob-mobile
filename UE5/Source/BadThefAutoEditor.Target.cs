using UnrealBuildTool;

public class BadThefAutoEditorTarget : TargetRules
{
    public BadThefAutoEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_1;
        ExtraModuleNames.Add("BadThefAuto");
    }
}
