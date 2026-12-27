using UnrealBuildTool;

public class WarehouseEditorTarget : TargetRules
{
    public WarehouseEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Warehouse");
    }
}
