"""ControlRange PIE. Capture the lit game world at fixed distances from the same yard."""
import json
import os
import traceback
import time
from pathlib import Path
import unreal as u

output=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Validation/BaseExterior'/os.environ.get('OV_TRIM_PASS','after')
output.mkdir(parents=True,exist_ok=True)
report={}
def run():
    editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    while not (world:=editor.get_game_world()) or not (pc:=u.GameplayStatics.get_player_controller(world,0)): yield
    assert pc.start_play_scenario('BaseTrial')
    u.WidgetLibrary.set_focus_to_game_viewport()
    base,=u.GameplayStatics.get_all_actors_of_class(world,u.OVBasePresentation)
    for flag in ('unlimited_construction','instant_construction','ignore_placement'): base.set_editor_property(flag,True)
    assert base.reserve_module('YardMedium',u.IntVector(6,3,0),0)
    body=next(c for c in base.get_components_by_class(u.StaticMeshComponent) if c.static_mesh and c.static_mesh.get_name()=='SM_OV_Base_YardMedium')
    center,extent,_=u.SystemLibrary.get_component_bounds(body)
    report['center']=[center.x,center.y,center.z]
    report['lights']=[dict(name=a.get_actor_label(),intensity=a.light_component.intensity,shadow_cm=a.light_component.dynamic_shadow_distance_movable_light,cascades=a.light_component.dynamic_shadow_cascades,shadow=a.light_component.cast_shadows) for a in u.GameplayStatics.get_all_actors_of_class(world,u.DirectionalLight)]
    trim=next(c for c in base.get_components_by_class(u.StaticMeshComponent) if c.static_mesh and c.static_mesh.get_name()=='SM_OV_Trim_YardMedium')
    primary=max(u.GameplayStatics.get_all_actors_of_class(world,u.DirectionalLight),key=lambda a:a.light_component.intensity).light_component
    live_range=primary.dynamic_shadow_distance_movable_light
    for name,dist,lift in [('Near',18500,.58),('Far',47000,.58),('Belly',20000,-.83)]:
        v=u.Vector(.45,-.89,lift).normal()*dist
        rot=u.MathLibrary.find_look_at_rotation(center+v,center)
        for k,val in [('camera_focus',center),('camera_yaw',rot.yaw),('camera_pitch',rot.pitch),('camera_distance',dist)]: pc.set_editor_property(k,val)
        pc.update_camera()

        for variant in ('original','updated'):
            trim.set_visibility(variant=='updated')
            primary.set_dynamic_shadow_distance_movable_light(live_range if variant=='updated' else 40000.)
            for _ in range(25): yield
            path=output/(name+'-'+variant+'-view.png')
            prior=path.stat().st_mtime_ns if path.exists() else 0
            deadline=time.monotonic()+45
            u.SystemLibrary.execute_console_command(world,'HighResShot 1280x800 filename="'+str(path)+'"',pc)
            while not path.exists() or path.stat().st_mtime_ns==prior:
                assert time.monotonic()<deadline,str(path)
                yield
    report['passed']=True
def tick(_):
    try: next(job); return
    except StopIteration: pass
    except Exception: report['error']=traceback.format_exc()
    (output/'Render.json').write_text(json.dumps(report,indent=2),encoding='utf8')
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()
job=run()
u.get_editor_subsystem(u.LevelEditorSubsystem).editor_request_begin_play()
handle=u.register_slate_post_tick_callback(tick)
