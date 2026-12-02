"""Import the catalog atlas produced by RenderBaseCatalog.py in the editor."""
import os
import tempfile
from pathlib import Path
import unreal

root = Path(os.environ.get("OV_CATALOG_OUTPUT", Path(tempfile.gettempdir()) / "OVBaseCatalog"))
task = unreal.AssetImportTask()
task.filename = str(root / "T_BaseCatalog.png")
task.destination_path = "/Game/Presentation/Base"
task.automated = True
task.replace_existing = True
task.save = True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
atlas = unreal.EditorAssetLibrary.load_asset(task.destination_path + "/T_BaseCatalog")
assert isinstance(atlas, unreal.Texture2D) and atlas.blueprint_get_size_x() == 1280 and atlas.blueprint_get_size_y() == 1024
atlas.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
atlas.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
assert unreal.EditorAssetLibrary.save_loaded_asset(atlas, False)
