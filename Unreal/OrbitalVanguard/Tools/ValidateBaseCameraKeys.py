"""Inject held Q/E through Enhanced Input and measure the camera during ControlRange PIE."""
import json
import time
import traceback
from pathlib import Path
import unreal as u

folder=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Validation/BaseExterior'
folder.mkdir(parents=True,exist_ok=True)
report={'samples':[]}
def frames(count):
    for _ in range(count): yield
def run():
    editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    timeout=time.monotonic()+60
    while not (world:=editor.get_game_world()) or not (pc:=u.GameplayStatics.get_player_controller(world,0)):
        assert time.monotonic()<timeout,'PIE startup'
        yield
    assert pc.start_play_scenario('BaseTrial')
    hud=pc.get_hud()
    u.WidgetLibrary.set_focus_to_game_viewport()
    yield from frames(10)
    for mode,action,key,sign in [('base',None,'E',1),('build','BaseBuild','Q',0),('minimized','BaseWin1_Min','Q',-1),
                                ('restored','BaseBuild','E',0),('files','BaseFiles','E',1)]:
        if action: hud.execute_ui_action(action)
        yield from frames(4)
        start=pc.get_editor_property('camera_yaw')
        u.SystemLibrary.execute_console_command(world,'Input.+key '+key+' 1',pc)
        yield from frames(9)
        end=pc.get_editor_property('camera_yaw')
        u.SystemLibrary.execute_console_command(world,'Input.-key '+key,pc)
        yield from frames(4)
        delta=(end-start+180)%360-180
        ok=abs(delta)<.01 if sign==0 else delta*sign>.01
        report['samples'].append(dict(mode=mode,key=key,delta=round(delta,2),passed=ok))
    assert all(row['passed'] for row in report['samples'])
    report['passed']=True
def tick(_):
    try: next(job); return
    except StopIteration: pass
    except Exception: report['error']=traceback.format_exc()
    (folder/'Keys.json').write_text(json.dumps(report,indent=2))
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()
job=run()
u.get_editor_subsystem(u.LevelEditorSubsystem).editor_request_begin_play()
handle=u.register_slate_post_tick_callback(tick)
