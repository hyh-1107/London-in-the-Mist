using UnrealBuildTool;
public class ThamesEditorTarget : TargetRules
{
 public ThamesEditorTarget(TargetInfo Target):base(Target){
  Type=TargetType.Editor;
  DefaultBuildSettings=BuildSettingsVersion.V7;
  IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_8;
  ExtraModuleNames.Add("Thames");
  ExtraModuleNames.Add("Runway");
  ExtraModuleNames.Add("ThamesForge");
 }
}
