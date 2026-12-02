"""Render the same bay with and without local fixtures in a real PIE viewport."""
import json
import time
import traceback
from pathlib import Path
import unreal as u

editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
output = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "Validation" / "YardOperations"
output.mkdir(parents=True, exist_ok=True)
facts = {}

def frames(count):
    for _ in range(count):
        yield

def run():
    deadline = time.monotonic() + 120
    world = editor.get_game_world()
    while not world or not u.GameplayStatics.get_player_controller(world, 0):
        if time.monotonic() > deadline:
            raise RuntimeError("PIE world timeout")
        yield
        world = editor.get_game_world()
    pc = u.GameplayStatics.get_player_controller(world, 0)
    assert pc.start_play_scenario("BaseTrial")
    station = u.GameplayStatics.get_actor_of_class(world, u.OVBasePresentation)
    assert station.prepare_operations_trial()
    assert station.order_hull(2, "corvette") and station.order_hull(2, "repair")
    if pc.get_editor_property("simulation_paused"):
        pc.action("Pause")
    pc.action("Speed1")
    for _ in range(90):
        pc.step_simulation(.25)
    pc.action("Pause")
    hud = pc.get_hud()
    hud.execute_ui_action("BaseCore")
    hud.execute_ui_action("BaseInspectNext")
    hud.execute_ui_action("BaseInspectNext")
    meshes = station.get_components_by_class(u.StaticMeshComponent)
    fixtures = [m for m in meshes if m.component_has_tag("BayFixture")]
    facts["lamps"] = {}
    for m in fixtures:
        key = str(m.get_attach_parent().get_editor_property("static_mesh").get_name())
        facts["lamps"][key] = facts["lamps"].get(key, 0) + 1
    assert fixtures, "No bay lights intersected the bay walls"
    hull = next(m for m in meshes if m.get_material(0) and m.get_material(0).get_name().startswith("M_Build_"))
    dock = next(m for m in meshes if m.get_editor_property("static_mesh") and "Dock" in m.get_editor_property("static_mesh").get_name() and "Ports" not in m.get_editor_property("static_mesh").get_name())
    def shot(name):
        yield from frames(20)
        path = output / (name + ".png")
        previous = path.stat().st_mtime_ns if path.exists() else 0
        u.SystemLibrary.execute_console_command(world, 'Shot filename="' + path.as_posix() + '" -nosuffix', pc)
        for _ in range(300):
            yield
            if path.exists() and path.stat().st_mtime_ns != previous and path.stat().st_size > 4096:
                break
        else:
            raise RuntimeError("Screenshot timeout " + str(path))

    for bay, focus, yaw in (("Yard",u.SystemLibrary.get_component_bounds(hull)[0],0),
                            ("Dock",dock.get_world_location() + u.Vector(0,0,2200),-90)):
        pc.set_editor_property("camera_focus", focus)
        pc.set_editor_property("camera_distance", 11000)
        pc.set_editor_property("camera_yaw", yaw)
        pc.set_editor_property("camera_pitch", -6)
        camera=pc.get_editor_property("range_camera")
        rotation=u.Rotator(pitch=-6,yaw=yaw)
        camera.set_actor_location_and_rotation(focus-u.MathLibrary.get_forward_vector(rotation)*11000,rotation,False,True)
        pc.set_view_target_with_blend(camera)
        for on in (False, True):
            for fixture in fixtures:
                fixture.set_visibility(on, True)
            yield from shot(bay + ("-Lit" if on else "-Unlit"))

    focus=u.SystemLibrary.get_component_bounds(hull)[0]
    pc.set_editor_property("camera_focus", focus)
    pc.set_editor_property("camera_distance", 2700)
    pc.set_editor_property("camera_yaw", 16)
    pc.set_editor_property("camera_pitch", -12)
    yield from shot("Yard-Build")
    assert pc.start_play_scenario("BaseTrial")
    station = u.GameplayStatics.get_actor_of_class(world, u.OVBasePresentation)
    for key in ("unlimited_construction","instant_construction","ignore_placement"):
        station.set_editor_property(key, True)
    assert station.reserve_module("Corridor", u.IntVector(0,3,0), 1)
    assert station.reserve_module("YardLarge", u.IntVector(-8,4,0), 0)
    assert station.is_module_connected(2)
    for x,y in ((10,12),(-20,12),(-20,-14)):
        assert station.reserve_module("YardLarge", u.IntVector(x,y,0), 0)
    station.set_trial_accounting(False, True)
    for hull in ("corvette","repair","frigate","corvette","repair"):
        assert station.order_hull(2,hull)
    if pc.get_editor_property("simulation_paused"):
        pc.action("Pause")
    for _ in range(48):
        pc.step_simulation(.25)
    pc.action("Pause")
    pc.set_editor_property("camera_focus", station.get_actor_location()+u.Vector(0,10000,2200))
    pc.set_editor_property("camera_distance", 40000)
    hud.execute_ui_action("BaseOperations")
    yield from shot("Parallel")
    hud.execute_ui_action("BaseDeveloper")
    yield from shot("Developer")
    lamps=station.get_components_by_class(u.PointLightComponent)
    facts["multiple_yards_lamps"]=len(lamps)
    facts["editor_frame_ms"]={}
    for distance in (32000,160000):
        pc.set_editor_property("camera_distance", distance)
        for on in (True,False):
            for l in lamps:
                l.set_visibility(on)
            yield from frames(20)
            times=[]
            for _ in range(40):
                t=time.perf_counter()
                yield
                times.append(1000*(time.perf_counter()-t))
            facts["editor_frame_ms"][f"{distance}_{on}"]=round(sum(times)/len(times),2)
    facts["passed"] = True

def tick(delta):
    try:
        next(job)
        return
    except StopIteration:
        pass
    except Exception:
        facts["error"] = traceback.format_exc()
    (output / "render.json").write_text(json.dumps(facts, ensure_ascii=False, indent=2), encoding="utf-8")
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()

job = run()
u.get_editor_subsystem(u.LevelEditorSubsystem).editor_request_begin_play()
handle = u.register_slate_post_tick_callback(tick)
