using UnrealBuildTool;
public class Thames : ModuleRules
{
 public Thames(ReadOnlyTargetRules Target) : base(Target) {
  PublicIncludePaths.Add(ModuleDirectory);
  PrivateDependencyModuleNames.Add("Runway");
  PrivateDependencyModuleNames.Add("VorbisAudioDecoder");
  PrivateIncludePaths.AddRange(new string[]{EngineDirectory + "/Source/Runtime/Renderer/Private",EngineDirectory + "/Source/Runtime/Renderer/Internal"});
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","PhysicsCore","AudioMixer"});
  PrivateDependencyModuleNames.AddRange(new string[]{"MoviePlayer","ImageCore","ProceduralMeshComponent","Slate","SlateCore","UMG","Json","JsonUtilities","RenderCore","Renderer","RHI","ApplicationCore","Projects","DLSSBlueprint","StreamlineBlueprint","StreamlineDLSSGBlueprint","StreamlineReflexBlueprint"});
  if (Target.Platform == UnrealTargetPlatform.Win64) PublicSystemLibraries.AddRange(new string[]{"dxgi.lib","sapi.lib","ole32.lib"});
 }
}
