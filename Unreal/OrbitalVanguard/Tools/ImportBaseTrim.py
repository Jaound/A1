"""Import Blender-generated exterior overlays. Does not modify the original hulls or sockets."""
import json
import os
from pathlib import Path
import unreal as u

source=Path(os.environ['OV_BASE_TRIM_OUTPUT'])
stats=json.loads((source/'trim.json').read_text())
assert len(stats)==16
folder='/Game/Presentation/Base/Exterior'
assets=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
edit=u.MaterialEditingLibrary
def asset(name,cls,factory):
    return assets.load_asset(folder+'/'+name) if assets.does_asset_exist(folder+'/'+name) else tools.create_asset(name,folder,cls,factory())
keys=('HullPlate','Graphite','Titanium')
if all(assets.does_asset_exist(folder+'/MI_Exterior'+k) for k in keys):
    materials={k:assets.load_asset(folder+'/MI_Exterior'+k) for k in keys}
else:
    master=asset('M_BaseExterior',u.Material,u.MaterialFactoryNew)
    edit.delete_all_material_expressions(master)
    master.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
    def node(cls,x,y): return edit.create_material_expression(master,cls,x,y)
    tint=node(u.MaterialExpressionVectorParameter,-420,-220)
    tint.set_editor_property('parameter_name','Paint')
    rough=node(u.MaterialExpressionScalarParameter,-420,-120)
    rough.set_editor_property('parameter_name','Roughness')
    metal=node(u.MaterialExpressionConstant,-420,-20)
    metal.set_editor_property('r',.38)
    for expr,out,prop in [(tint,'RGB',u.MaterialProperty.MP_BASE_COLOR),(rough,'',u.MaterialProperty.MP_ROUGHNESS),(metal,'',u.MaterialProperty.MP_METALLIC)]:
        assert edit.connect_material_property(expr,out,prop)
    world=node(u.MaterialExpressionWorldPosition,-730,140)
    clip=node(u.MaterialExpressionCustom,-270,180)
    clip.set_editor_property('code','return Work < 0.5 || Pos.z <= Top ? 1.0 : 0.0;')
    clip.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
    keys=['Pos','Top','Work']
    inputs=[]
    for key in keys:
        spec=u.CustomInput()
        spec.set_editor_property('input_name',key)
        inputs.append(spec)
    clip.set_editor_property('inputs',inputs)
    for i,key in enumerate(keys):
        expr=world
        if i:
            expr=node(u.MaterialExpressionScalarParameter,-730,140+i*100)
            expr.set_editor_property('parameter_name',key)
            expr.set_editor_property('use_custom_primitive_data',True)
            expr.set_editor_property('primitive_data_index',i-1)
        assert edit.connect_material_expressions(expr,'',clip,key)
    assert edit.connect_material_property(clip,'',u.MaterialProperty.MP_OPACITY_MASK)
    edit.recompile_material(master)
    assert assets.save_loaded_asset(master,False)
    materials={}
    for name,color,r in [('HullPlate',(.39,.35,.29),.62),('Graphite',(.065,.08,.085),.83),('Titanium',(.22,.24,.25),.51)]:
        inst=asset('MI_Exterior'+name,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew)
        edit.set_material_instance_parent(inst,master)
        edit.set_material_instance_vector_parameter_value(inst,'Paint',u.LinearColor(*color,1))
        edit.set_material_instance_scalar_parameter_value(inst,'Roughness',r)
        assert assets.save_loaded_asset(inst,False)
        materials[name]=inst
for name,data in stats.items():
    if not data['faces']: continue
    stem='SM_OV_Trim_'+name
    cfg=u.FbxImportUI()
    cfg.import_mesh=True
    cfg.import_as_skeletal=False
    cfg.automated_import_should_detect_type=False
    cfg.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH
    cfg.import_materials=False
    cfg.import_textures=False
    cfg.static_mesh_import_data.auto_generate_collision=False
    cfg.static_mesh_import_data.combine_meshes=True
    task=u.AssetImportTask()
    task.filename=str(source/(stem+'.fbx'))
    task.destination_path=folder
    task.destination_name=stem
    task.factory=u.FbxFactory()
    task.options=cfg
    task.replace_existing=True
    task.automated=True
    tools.import_asset_tasks([task])
    mesh=assets.load_asset(folder+'/'+stem)
    assert mesh and mesh.get_num_triangles(0)>=data['faces'],stem
    for i,slot in enumerate(mesh.get_editor_property('static_materials')):
        key=str(slot.get_editor_property('imported_material_slot_name'))
        mesh.set_material(i,materials[key])
    assert assets.save_loaded_asset(mesh,False)
    u.log('OV_TRIM_SAVED '+name)
