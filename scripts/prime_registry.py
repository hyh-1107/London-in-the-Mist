"""Run in the editor. Editor -game reads but never writes this index."""
import unreal

registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
registry.wait_for_completion()
if not registry.get_assets_by_package_name("/Game/Thames/Maps/PlaneWalk"):
    raise RuntimeError("PlaneWalk is absent from the asset registry")
unreal.log("THAMES_REGISTRY_READY")
