using UnrealBuildTool;
public class ThamesForge : ModuleRules
{
 public ThamesForge(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","UnrealEd","Thames"});
  PrivateDependencyModuleNames.AddRange(new string[]{"AssetTools","AssetRegistry","Json","JsonUtilities","MaterialEditor","MeshDescription","AnimationCore","SkeletalMeshDescription","SkeletalMeshUtilitiesCommon","StaticMeshDescription","MeshUtilities","PhysicsCore","RenderCore","RHI","Projects","WorldPartitionEditor","EditorScriptingUtilities","LevelEditor","ImageWrapper","ImageCore","MeshMergeUtilities","Landscape","GeometryCore"});
 }
}
