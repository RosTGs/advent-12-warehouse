using UnrealBuildTool;

public class WarehouseTarget : TargetRules
{
    public WarehouseTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Warehouse");
    }
}
