"""Exercise normal controller, station, and tactical commands. Separate QA slots only."""
import json
import time
import traceback
from pathlib import Path
import unreal as u

cmd = u.SystemLibrary.get_command_line()
if "-OVCampaignQA" not in cmd:
    raise RuntimeError("Launch with -OVCampaignQA to avoid writing player slots")
out = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/"Validation"/"Solaris"
out.mkdir(parents=True, exist_ok=True)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
front = "-OVSolarisFront" in cmd
report = {"checks": [], "runs": []}
report_name = "Cygnus.json" if "-OVSoloCapture" in cmd else "Front.json" if front else "Boarding.json" if "-OVResumeBoarding" in cmd else "PIE.json"
start = time.monotonic()


def flush():
    (out/report_name).write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding="utf-8")


def check(label, result):
    if not result:
        raise AssertionError(label)
    report["checks"].append(label)
    u.log("SOLARIS_QA OK "+label)
    flush()


def play():
    while not (world:=editor.get_game_world()) or not (pc:=u.GameplayStatics.get_player_controller(world,0)):
        if time.monotonic()-start>100:
            raise TimeoutError("no PIE")
        yield
    hud=pc.get_hud()
    act=pc.campaign_action
    def state():
        return pc.campaign_report().split("|")
    def where():
        return tuple(map(int,state()[1:3]))
    def record():
        report["runs"].append(pc.campaign_report())
        flush()
    def run_for(seconds,goal=None):
        for i in range(int(seconds*10)):
            if goal and i%5==0 and where()==goal:
                break
            pc.step_simulation(.1)
        record()
        if goal:
            check("C%02d.%d"%goal,where()==goal)
    def atlas():
        if state()[6]=="0":
            check("open atlas",act("Atlas"))
    def close():
        if state()[6]=="1":
            act("MapClose")
    def speed():
        act("Map1")
    def order(*actions):
        for key in actions:
            if not act(key):
                record()
                raise AssertionError(key+" "+pc.campaign_report())
    def jump(at,seconds):
        atlas()
        order("MapSector"+str(at),"MapGo")
        speed()
        for i in range(int(seconds*10)):
            pc.step_simulation(.1)
            if i%5==0 and int(state()[3])==at:
                break
        record()
        check("arrival "+str(at),int(state()[3])==at)
    def photo(name):
        if "-OVCampaignPhotos" not in cmd:
            return
        u.WidgetLibrary.set_focus_to_game_viewport()
        for i in range(42): yield
        path=out/(name+".png")
        u.SystemLibrary.execute_console_command(world, f'Shot showui -nosuffix filename="{path.as_posix()}"')
        for i in range(16): yield
    def test_mode(mode):
        check(mode,pc.start_play_scenario(mode))
        pc.step_simulation(.05)
        record()
        check(mode+" paused",pc.simulation_paused)
        check(mode+" base unique",len(u.GameplayStatics.get_all_actors_of_class(world,u.OVBasePresentation))==1)
        check(mode+" active",state()[0]==mode)
    u.WidgetLibrary.set_focus_to_game_viewport()
    for i in range(5):yield
    if "-OVSoloCapture" in cmd:
        test_mode("ScenarioCygnusBoarding")
        order("CampOrbit")
        speed()
        for i in range(175):
            if state()[8]=="1" or state()[9]=="1":
                break
            if pc.simulation_paused: speed()
            if where()==(7,1) and not report.get("launched"):
                report["launched"]=act("CampLaunch")
            if where()==(7,2):
                act("CampBoard")
            for j in range(15): pc.step_simulation(.2)
            record()
        check("cygnus outcome",state()[8]=="1" or state()[9]=="1")
        return
    if front:
        order("LoadActIII")
        check("handover bookmark",where()==(9,0) and int(state()[4])==3)
        atlas()
        check("inspect both bypass gates",act("MapSector10") and act("MapSector14"))
        jump(13,240)
        if pc.simulation_paused:
            act("MapConfirm")
        order("MapSector13","MapAttack")
        pc.step_simulation(.1)
        check("act III defense",state()[7]=="1" and state()[6]=="0")
        order("CampEngage")
        speed()
        def fight(cap):
            for i in range(cap):
                for j in range(20):
                    pc.step_simulation(.25)
                record()
                if state()[7]=="0" or state()[8:10]!=["0","0"]:break
        fight(100)
        check("act III battle concluded",state()[7]=="0")
        report["actIII"]=pc.campaign_report()
        yield
        test_mode("ScenarioAegisBreach")
        jump(13,80)
        order("MapConfirm")
        pc.step_simulation(.1)
        order("CampEngage")
        speed()
        fight(130)
        report["siege"]=pc.campaign_report()
        if where()==(9,0):
            jump(17,180)
            order("MapSector17","MapMine")
            run_for(1)
        check("aegis victory",state()[8]=="1")
        yield
        test_mode("ScenarioOmegaFinale")
        order("CampEngage")
        speed()
        fight(150)
        report["omega"]=pc.campaign_report()
        check("omega ended",state()[8]=="1" or state()[9]=="1")
        return
    if "-OVResumeBoarding" in cmd:
        order("Load")
        check("C07 checkpoint",where()==(7,1))
        speed()
    else:
        hud.open_title_screen()
        order("Menu")
        yield from photo("01-Operations")
        order("Back")
        for mode in ["CampaignSandbox","ScenarioAegisBreach","ScenarioCygnusBoarding","ScenarioOmegaFinale"]:
            try:
                test_mode(mode)
                if mode=="CampaignSandbox":
                    yield from photo("02-Atlas")
                    order("MapSector1","MapGo")
                    run_for(3)
                    check("pause travel",int(state()[3])==0)
                    speed()
                    run_for(34)
                    check("belt",int(state()[3])==1)
                    close()
                    check("manual save",act("Save"))
                    n=len(pc.ships)
                    check("reload",act("Load"))
                    check("same fleet & sector",len(pc.ships)==n and int(state()[3])==1)
                if mode=="ScenarioAegisBreach":
                    jump(13,65)
                    check("blocked",pc.simulation_paused)
                    order("MapConfirm")
                    pc.step_simulation(.1)
                    check("siege",state()[7]=="1")
                if mode=="ScenarioCygnusBoarding":
                    yield from photo("03-Cygnus")
                if mode=="ScenarioOmegaFinale":
                    yield from photo("04-Omega")
                check(mode+" tactical clock",act("Map2"))
                run_for(2)
            except Exception:
                report[mode]=traceback.format_exc()
                flush()
            yield
        test_mode("CampaignGuided")
        yield from photo("05-Solaris")
        order("Rally")
        for _ in range(30):
            pc.apply_camera_input(u.Vector2D(),u.Vector(1,0,0),0,0,.1)
        pc.update_camera()
        run_for(1,(1,1))
        order("CampAlpha")
        run_for(1)
        check("paused move accepted",pc.simulation_paused and where()==(1,1))
        speed()
        run_for(120,(1,2))
        order("CampEngage")
        speed()
        run_for(300,(2,0))
        yield from photo("06-Base")
        order("Industry")
        speed()
        run_for(200,(2,1))
        order("Industry")
        run_for(200,(2,2))
        order("Industry")
        run_for(3,(3,0))
        order("Industry")
        run_for(500,(3,1))
        jump(1,50)
        order("MapSector1","MapMine")
        run_for(2,(3,2))
        order("MapShuttle")
        run_for(200,(4,0))
        order("MapSector5","MapBeacon")
        run_for(2,(4,1))
        jump(4,120)
        order("MapSector4","MapFort","MapBlock","MapRail","MapFlak")
        run_for(2,(4,2))
        order("MapHold")
        run_for(1)
        close()
        order("CampEngage")
        speed()
        run_for(360,(5,0))
        order("Industry")
        run_for(500,(5,1))
        jump(9,120)
        run_for(1,(5,2))
        close()
        for i in range(40):
            if where()!=(5,2):break
            act("CampEngage")
            speed()
            run_for(10)
        check("C06",where()==(6,0))
        jump(13,240)
        order("MapConfirm")
        run_for(1,(6,1))
        order("MapRetreat")
        speed()
        run_for(80,(6,2))
        order("MapSector10","MapBeacon")
        run_for(3,(7,0))
        jump(7,240)
        close()
        order("CampOrbit")
        speed()
        run_for(80,(7,1))
        check("before boarding save",act("Save"))
    order("CampLaunch")
    for i in range(80):
        if where()!=(7,1) or state()[10]=="CampRetry":break
        if pc.simulation_paused:
            speed()
        run_for(5)
    check("enemy defenses down",where()==(7,2))
    for i in range(75):
        if where()!=(7,2):break
        act("CampBoard")
        speed()
        run_for(8)
    check("handover",where()==(8,0))
    order("Handover")
    run_for(2,(8,1))
    atlas()
    order("MapOffensive")
    run_for(2,(9,0))
    check("reload act III",act("Resume") and where()==(9,0))
    check("regression",pc.start_play_scenario("BaseTrial") and pc.campaign_report()=="Idle")


def tick(_):
    try:
        next(steps)
        return
    except StopIteration:
        report["passed"]=not any("Traceback" in str(x) for x in report.values())
    except Exception:
        report["passed"]=False
        report["error"]=traceback.format_exc()
        world=editor.get_game_world()
        if world:
            report["last"]=u.GameplayStatics.get_player_controller(world,0).campaign_report()
    flush()
    u.log("SOLARIS_QA END "+str(report["passed"]))
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()


steps=play()
editor_play=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor_play.editor_request_begin_play()
handle=u.register_slate_post_tick_callback(tick)
