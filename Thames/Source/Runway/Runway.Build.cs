using UnrealBuildTool;
public class Runway : ModuleRules
{
 public Runway(ReadOnlyTargetRules target) : base(target) {
  bUseUnity=false;
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine"});
 }
}