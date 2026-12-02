"""Capture the physical port and suspended underside through the normal PIE viewport."""
import traceback
import time
from pathlib import Path
import unreal as u

folder=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Validation/BasePortSeats'
folder.mkdir(parents=True,exist_ok=True)

def capture():
    editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    while not (world:=editor.get_game_world()) or not (pc:=u.GameplayStatics.get_player_controller(world,0)): yield
    # Prime the game viewport and sky on a real trial before framing either assembly.
    assert pc.start_play_scenario('BaseTrial')
    u.WidgetLibrary.set_focus_to_game_viewport()
    for _ in range(65): yield
    for kind,asset,cell,turn,corridor,key in [
        ('Defense','DefensePlatform',(-6,0),2,(-3,0,2),'XN'),
        ('YardMedium','YardMedium',(-5,4),0,(0,3,1),'YN')
    ]:
        assert pc.start_play_scenario('BaseTrial')
        u.WidgetLibrary.set_focus_to_game_viewport()
        base,=u.GameplayStatics.get_all_actors_of_class(world,u.OVBasePresentation)
        for prop in ('unlimited_construction','instant_construction'): base.set_editor_property(prop,True)
        ship,=pc.get_editor_property('ships')
        away=u.Vector(200000,200000,20000)
        ship.set_actor_location(away,False,True)
        ship.set_destination(away)
        x,y,r=corridor
        assert base.reserve_module('Corridor',u.IntVector(x,y,0),r)
        if kind=='Defense':
            for cell_x in (-4,-5):
                assert base.reserve_module('Corridor',u.IntVector(cell_x,0,0),r)
        assert base.reserve_module(kind,u.IntVector(*cell,0),turn)
        parts={c.static_mesh.get_name():c for c in base.get_components_by_class(u.StaticMeshComponent) if c.static_mesh}
        body=parts['SM_OV_Base_'+asset]
        port=body.get_socket_location(key)
        axis=u.MathLibrary.get_forward_vector(body.get_socket_rotation(key))
        side=u.MathLibrary.get_right_vector(body.get_socket_rotation(key))
        center,extent,_=u.SystemLibrary.get_component_bounds(body)
        views=[(asset+'-port',port+axis*250,port+axis*2400+side*3600+u.Vector(0,0,1750))]
        if kind=='YardMedium': views.append(('YardMedium-underside',center,center+u.Vector(-6200,9800,-9700)))
        if kind=='Defense':
            # Keep the core outside the camera frustum and allow the sky and streamed hull to settle.
            views=[(asset+'-port',port,port+axis*2500+side*4400+u.Vector(0,0,1500))]
        for label,aim,eye in views:
            rot=u.MathLibrary.find_look_at_rotation(eye,aim)
            for prop,val in [('camera_focus',aim),('camera_yaw',rot.yaw),('camera_pitch',rot.pitch),('camera_distance',(eye-aim).length())]:
                pc.set_editor_property(prop,val)
            pc.update_camera()
            settle=time.monotonic()+4
            while time.monotonic()<settle: yield
            path=folder/(label+'.png')
            prior=path.stat().st_mtime_ns if path.exists() else 0
            u.SystemLibrary.execute_console_command(world,'HighResShot 1280x800 filename="'+str(path)+'"',pc)
            end=time.monotonic()+60
            while not path.exists() or path.stat().st_mtime_ns==prior:
                assert time.monotonic()<end,label
                yield

def tick(_):
    try: next(job); return
    except StopIteration: u.log('OV_PORT_SEAT_CAPTURES_OK')
    except Exception: u.log_error(traceback.format_exc())
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()

job=capture()
u.get_editor_subsystem(u.LevelEditorSubsystem).editor_request_begin_play()
handle=u.register_slate_post_tick_callback(tick)
