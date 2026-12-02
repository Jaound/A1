"""Bake construction-only variants with the original ship shading and a world-height cut."""
import unreal as u

assets = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
root = "/Game/Presentation/Base/Construction"
assets.make_directory(root)
sources = {p.split("/")[-2][:-4].lower(): p.split(".")[0]
           for p in assets.list_assets("/Game/Presentation/Ships")
           if p.endswith("/M_Readable.M_Readable") and p.split("/")[-2].endswith("Full")}
sources.pop("fighter", None)  # Aircraft are produced by carriers.
sources["corvette"] = "/Game/Presentation/PC14Full/M_PC14_FieldReadable"
for hull, source in sources.items():
    dest = root + "/M_Build_" + hull
    mat = assets.load_asset(dest) if assets.does_asset_exist(dest) else assets.duplicate_asset(source, dest)
    if not mat:
        raise RuntimeError(source)
    if "BuildHeight" in map(str, edit.get_scalar_parameter_names(mat)):
        continue
    mat.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
    height = edit.create_material_expression(mat, u.MaterialExpressionScalarParameter, -700, 1400)
    height.set_editor_property("parameter_name", "BuildHeight")
    height.set_editor_property("use_custom_primitive_data", True)
    height.set_editor_property("primitive_data_index", 0)
    pos = edit.create_material_expression(mat, u.MaterialExpressionWorldPosition, -700, 1200)
    cut = edit.create_material_expression(mat, u.MaterialExpressionCustom, -350, 1200)
    pins = []
    for key in ("Pos", "Top"):
        pin = u.CustomInput()
        pin.set_editor_property("input_name", key)
        pins.append(pin)
    cut.set_editor_property("inputs", pins)
    cut.set_editor_property("code", "return Pos.z <= Top ? 1.0 : 0.0;")
    cut.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT1)
    assert edit.connect_material_expressions(height, "", cut, "Top")
    assert edit.connect_material_expressions(pos, "", cut, "Pos")
    assert edit.connect_material_property(cut, "", u.MaterialProperty.MP_OPACITY_MASK)
    edit.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)
assert len(sources) == 16, sources
u.log("Yard construction materials ready: " + str(len(sources)))
