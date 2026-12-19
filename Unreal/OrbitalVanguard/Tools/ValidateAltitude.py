"""ControlRange PIE. Project real world points and exercise the RMB controller API.

Launch UnrealEditor with -ExecCmds="py <absolute path>/ValidateAltitude.py".
This does not synthesize OS mouse events or assign ship destinations directly.
"""
import json
import math
import time
import traceback
from pathlib import Path

import unreal as u


editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
output = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "Validation/Altitude"
output.mkdir(parents=True, exist_ok=True)
report = {"kind": "PIE projected pixels, controller press and release", "checks": []}
deadline = time.monotonic() + 120


def check(name, passed, **metrics):
    report["checks"].append({"name": name, "passed": bool(passed), **metrics})
    if not passed:
        raise AssertionError(name)


def moving(ship):
    return ship.get_editor_property("has_destination")


def target(ship):
    p = ship.get_editor_property("destination")
    return u.Vector(p.x, p.y, p.z)


def xyz(p):
    return [round(n / 100, 3) for n in (p.x, p.y, p.z)]


def planar(a, b):
    return math.hypot(a.x - b.x, a.y - b.y)


def near(a, b):
    return planar(a, b) < 1 and abs(a.z - b.z) < 1  # 1 cm


def run():
    while True:
        world = editor.get_game_world()
        pc = u.GameplayStatics.get_player_controller(world, 0) if world else None
        if pc and pc.get_hud():
            break
        yield

    hud, play = pc.get_hud(), pc.get_play_scenario()
    hud.open_title_screen()
    menu = hud.get_title_screen()
    menu.open_practice()
    menu.select_practice(0)
    menu.launch_practice()
    check("Chapter 1 from title", play.practice_chapter == 0 and not hud.is_title_screen_open())
    lead, wing = list(pc.get_editor_property("ships"))

    def pause(value):
        if pc.simulation_paused != value:
            pc.action("Pause")

    def camera(focus, pitch=-30, distance=80000):
        pc.set_editor_property("camera_focus", focus)
        pc.set_editor_property("camera_yaw", 0.0)
        pc.set_editor_property("camera_pitch", float(pitch))
        pc.set_editor_property("camera_distance", float(distance))
        pc.update_camera()
        for _ in range(4):  # let the player camera manager update the projection
            yield

    def pixel(point):
        cursor = pc.project_world_location_to_screen(point)
        if cursor is None:
            raise AssertionError("Projection failed " + str(point))
        return u.Vector2D(round(cursor.x), round(cursor.y))

    def gesture(cursor, up=0, right=0, shift=False, valid_release=True):
        end = u.Vector2D(cursor.x + right, cursor.y - up)
        pc.handle_right_move(True, cursor, True, shift, False)
        if moving(lead):
            raise AssertionError("Press issued an order before release")
        pc.handle_right_move(False, end, valid_release, shift, False)
        return end

    def capture(name):
        path = (output / (name + ".png")).as_posix()
        u.SystemLibrary.execute_console_command(world, "Shot SHOWUI filename=" + path + " -nosuffix", pc)
        for _ in range(4):
            yield

    def arrive(label, *ships):
        orders = [target(s) for s in ships]
        before = [s.get_actor_location() for s in ships]
        pc.step_simulation(.5)
        check(label + " paused", pc.simulation_paused and all(
            moving(s) and near(s.get_actor_location(), p) for s, p in zip(ships, before)))
        pause(False)
        for _ in range(600):
            pc.step_simulation(.2)
            play.observe_practice()
            if not any(moving(s) for s in ships):
                break
        pause(True)
        actual = [s.get_actor_location() for s in ships]
        check(label + " arrival", all(not moving(s) and near(p, d)
              for s, p, d in zip(ships, actual, orders)), start_m=list(map(xyz, before)),
              ordered_m=list(map(xyz, orders)), actual_m=list(map(xyz, actual)))

    def advance(label):
        play.observe_practice()
        check(label, play.advance_practice())

    pause(True)
    pc.apply_camera_input(u.Vector2D(), u.Vector(1, 0, 0), 0, 0, .1)
    advance("Pan")
    pc.apply_camera_input(u.Vector2D(50, 10), u.Vector(), 0, 0, .1)
    advance("Orbit")
    pc.apply_camera_input(u.Vector2D(), u.Vector(), 0, 1, .1)
    advance("Zoom")
    pc.select_ship(lead)
    advance("Select")
    pc.select_additional(wing)
    advance("Multi-select")
    pc.select_ship(lead)
    # OVPractice.cpp uses these offsets from the position at the start of each step.
    plane_goal = lead.get_actor_location() + u.Vector(7000, 4500, 0)
    yield from camera(plane_goal)
    report["viewport"] = list(pc.get_viewport_size())
    gesture(pixel(plane_goal))
    check("Plane marker", moving(lead) and near(target(lead), plane_goal))
    arrive("Plane marker", lead)
    advance("Plane objective")

    origin = lead.get_actor_location()
    goal = origin + u.Vector(7000, 4500, 4000)
    foot = u.Vector(goal.x, goal.y, origin.z)
    yield from camera(goal)
    mark = pixel(goal)
    yield from capture("PracticeAim")
    # The old plane intersection was about 69 m beyond this target at 30 degrees.
    gesture(pixel(foot))
    check("Foot marker on ship plane", moving(lead) and near(target(lead), foot))
    lead.stop_movement()
    # Find a whole-pixel drag for this viewport instead of assuming a sensitivity.
    lo, hi = 9, int(mark.y) - 1
    while lo <= hi:
        up = (lo + hi) // 2
        gesture(mark, up)
        command = target(lead)
        if not moving(lead) or planar(command, goal) >= 1:
            break
        if abs(command.z - goal.z) < 300:
            break
        lead.stop_movement()
        if command.z < goal.z:
            lo = up + 1
        else:
            hi = up - 1
    check("Raised marker snaps XY and keeps manual Z", moving(lead) and
          planar(target(lead), goal) < 1 and abs(target(lead).z - goal.z) < 300,
          goal_m=xyz(goal), actual_order_m=xyz(target(lead)))
    play.observe_practice()
    check("No completion at command time", not play.practice_ready)
    arrive("Raised marker", lead)
    advance("Height objective")
    # Leave the last objectives incomplete so the player completion mask is untouched.

    start = lead.get_actor_location()
    yield from camera(start)
    cursor = pixel(start)
    gesture(cursor, 48, valid_release=False)
    check("Off-field release cancels", not moving(lead))
    gesture(cursor, 48, shift=True)
    fine = target(lead).z - start.z
    check("Fine ascent", moving(lead) and fine > 0)
    lead.stop_movement()
    end = gesture(cursor, 48, right=24)
    normal = target(lead).z - start.z
    check("In-place climb with lateral mouse drift", moving(lead) and
          planar(start, target(lead)) < 1 and normal > fine,
          fine_m=fine / 100, normal_m=normal / 100)
    arrive("In-place climb", lead)
    pc.handle_right_move(False, end, True, False, False)
    check("Duplicate release ignored", not moving(lead))

    high = lead.get_actor_location()
    yield from camera(high)
    gesture(pixel(high), -32, right=-22)
    check("In-place descent", moving(lead) and planar(high, target(lead)) < 1 and target(lead).z < high.z)
    arrive("In-place descent", lead)

    pc.select_additional(wing)
    leader = lead.get_actor_location()
    separation = wing.get_actor_location() - leader
    yield from camera(leader)
    gesture(pixel(leader), 36)
    check("Group lift preserves XYZ offsets", moving(lead) and moving(wing)
          and near(target(wing) - target(lead), separation)
          and planar(target(lead), leader) < 1 and target(lead).z > leader.z)
    yield from capture("GroupLift")
    arrive("Group lift", lead, wing)
    point = lead.get_actor_location() + u.Vector(8500, -6700, 0)
    yield from camera(point, pitch=-50)
    gesture(pixel(point), -33)
    check("Group horizontal and descending command", moving(lead) and moving(wing)
          and planar(target(lead), point) < 500 and target(lead).z < point.z
          and near(target(wing) - target(lead), separation))
    arrive("Group horizontal and descending", lead, wing)
    check("Final group spacing", near(wing.get_actor_location() - lead.get_actor_location(), separation))
    # Verify the alternate V path in the same active scenario as the RMB gestures.
    leader = lead.get_actor_location()
    eye = leader + u.Vector(1500, 1100, 30000)
    down = u.Vector(0, 0, -1)
    pc.action("Move")
    pc.sample_order_cursor(eye, down, 250, False, False)
    pc.sample_order_cursor(eye, down, 250, True, False)
    pc.sample_order_cursor(eye, down, 220, True, False)
    expected = pc.get_editor_property("preview")
    check("Precision drag locks first XY", planar(expected, eye) < 1 and expected.z > leader.z)
    pc.sample_order_cursor(eye, down, 100, True, True)
    pc.sample_order_cursor(eye, down, 50, True, False)
    check("Precision re-entry does not jump", near(expected, pc.get_editor_property("preview")))
    pc.action("Confirm")
    check("Precision group confirm", near(target(lead), expected) and near(target(wing)-target(lead),separation))
    arrive("Precision group", lead, wing)
    # Use the precision path with a genuine ray, then replace it with a grazing ray.
    # Enter may not commit the previous valid point after the ray becomes invalid.
    lead_pos = lead.get_actor_location()
    eye = lead_pos + u.Vector(1000, 4000, 30000)
    pc.action("Move")
    pc.sample_order_cursor(eye, u.Vector(0, 0, -1), 260, False, False)
    pc.sample_order_cursor(eye, u.Vector(1, 0, 0), 250, False, False)
    pc.action("Confirm")
    check("Invalid precision ray cannot commit stale preview", not moving(lead) and not moving(wing))
    pc.action("Cancel")
    # A neighbouring ship would leave the battlefield if only the primary hull were checked.
    axis = "x" if abs(separation.x) > abs(separation.y) else "y"
    component = getattr(separation, axis)
    edge = u.Vector(0, 0, lead_pos.z)
    setattr(edge, axis, math.copysign(180000, component) - component * .5)
    yield from camera(edge, pitch=-55)
    gesture(pixel(edge))
    check("Wing outside boundary cancels group", not moving(lead) and not moving(wing))
    outside = u.Vector(190000, 0, lead_pos.z)
    yield from camera(outside, pitch=-55)
    gesture(pixel(outside))
    check("Off-map point does not become a boundary order", not moving(lead) and not moving(wing))
    horizon = lead.get_actor_location() + u.Vector(0, 20000, 0)
    yield from camera(horizon, pitch=0)
    gesture(pixel(horizon), 30)
    check("Horizontal invalid ray rejected", not moving(lead) and not moving(wing))
    hud.execute_ui_action("PracticeIndex")
    check("Return to title", play.practice_chapter == -1 and hud.is_title_screen_open())


def tick(_):
    try:
        if time.monotonic() > deadline:
            raise TimeoutError("PIE validation timed out")
        next(job)
        return
    except StopIteration:
        report["passed"] = True
    except Exception:
        report["passed"] = False
        report["error"] = traceback.format_exc()
        u.log_error(report["error"])
    (output / "PIE.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()


job = run()
u.get_editor_subsystem(u.LevelEditorSubsystem).editor_request_begin_play()
handle = u.register_slate_post_tick_callback(tick)
