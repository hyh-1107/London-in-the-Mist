using UnrealBuildTool;
public class ThamesTarget : TargetRules
{
 public ThamesTarget(TargetInfo Target):base(Target){
  Type=TargetType.Game;
  DefaultBuildSettings=BuildSettingsVersion.V7;
  IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_8;
  ExtraModuleNames.Add("Thames");
  ExtraModuleNames.Add("Runway");
 }
}
