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
reports = (
    ("-OVReviewUI", "Interface.json"),
    ("-OVSolarisSample", "Sample.json"),
    ("-OVPursuitFinish", "Finish.json"),
    ("-OVSolarisPursuit", "Pursuit.json"),
    ("-OVWings", "Wings.json"),
    ("-OVSoloCapture", "Cygnus.json"),
    ("-OVSolarisFront", "Front.json"),
    ("-OVResumeBoarding", "Boarding.json"),
)
report_name = next((filename for flag,filename in reports if flag in cmd), "PIE.json")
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
    if "-OVReviewUI" in cmd:
        order("LoadActIII")
        atlas()
        check("Open Act III atlas",where()==(9,0) and state()[6]=="1")
        order("MapBreakthrough","MapSector14","MapGo")
        check("Route ready while paused",pc.simulation_paused and state()[29]=="1")
        order("MapStop")
        record()
        check("Stop at next sector receipt","항해를 마칩니다" in state()[13])
        yield from photo("Review-Transit")
        close()
        order("Fold")
        yield from photo("Review-Compact")
        order("Expand")
        yield from photo("Review-Brief")
        test_mode("ScenarioAegisBreach")
        jump(13,65)
        check("Interdiction holds until confirmed",pc.simulation_paused and state()[21]=="1")
        yield from photo("Review-Interdict")
        order("MapConfirm")
        pc.step_simulation(.1)
        check("Aegis siege opens",state()[7]=="1")
        return
    if "-OVSoloCapture" in cmd:
        test_mode("ScenarioCygnusBoarding")
        order("CampOrbit")
        speed()
        for i in range(240):
            if state()[8]=="1" or state()[9]=="1":
                break
            if pc.simulation_paused: speed()
            if where()==(7,1) and not report.get("launched"):
                report["launched"]=act("CampLaunch")
            if where()==(7,2) and (not report.get("boardOrder") or i%4==0):
                report["boardOrder"]=act("CampBoard") or report.get("boardOrder",False)
            for j in range(15): pc.step_simulation(.2)
            record()
        check("cygnus strike ordered",report.get("launched"))
        check("cygnus defenses suppressed and team dispatched",report.get("boardOrder"))
        check("cygnus bridge captured and prize escaped",state()[8]=="1" and state()[9]=="0")
        return
    def engage(cap):
        order("CampEngage")
        speed()
        for i in range(cap):
            for j in range(20):
                pc.step_simulation(.25)
            if i%5==0: record()
            if state()[7]=="0" or state()[8:10]!=["0","0"]:break
        record()
    def wings():
        test_mode("ScenarioOmegaFinale")
        check("north rally",state()[3]=="25" and state()[6]=="1" and state()[28]=="32")
        order("MapSouthWing")
        check("south rally",state()[3]=="32" and state()[14]=="39")
        order("MapNorthWing","MapPincer")
        check("joint orders committed",not act("MapStop"))
        speed()
        for i in range(660):
            pc.step_simulation(.1)
            if state()[3]=="38":break
        record()
        check("two interceptions",state()[3]=="38" and state()[28]=="39" and state()[21]=="1")
        order("MapConfirm","MapAttack")
        pc.step_simulation(.1)
        check("both gates in the same tactical session",state()[7]=="1" and state()[6]=="0" and pc.simulation_paused)
        def deployed():
            return [(s.get_editor_property("ship_name"),s.get_actor_location()) for s in pc.ships if s]
        def near(ships,sign):
            return [(name,p) for name,p in ships if sign*p.y>100000]
        def advancing(ships,sign):
            return sum(p.x>-155000 for _,p in near(ships,sign))
        before=deployed()
        for side in (-1,1):
            check("fortress and wing present "+str(side),len(near(before,side))>=7 and
                  any("관문 요새" in name for name,_ in near(before,side)))
        order("CampSouth")
        check("southern camera",pc.camera_focus.y>100000)
        order("CampNorth","CampEngage")
        check("northern camera and held clock",pc.camera_focus.y<-100000 and pc.simulation_paused)
        yield from photo("Review-North")
        speed()
        run_for(20)
        after=deployed()
        for side in (-1,1):
            check("both formations advance on one clock "+str(side),advancing(after,side)>advancing(before,side))
        order("CampSouth","Save","LoadBattle")
        check("live two-front restore",pc.simulation_paused and state()[7]=="1" and pc.camera_focus.y>100000)
        restored=deployed()
        check("all tactical locations preserved",len(restored)==len(after) and all(
            name==other and (p-q).length()<1 for (name,p),(other,q) in zip(after,restored)))
        yield from photo("Review-South")
        engage(160)
        check("wings united",state()[17]=="1" and state()[8:10]==["0","0"])
        jump(34,50)
        order("MapSector34","MapAttack")
        pc.step_simulation(.1)
        engage(180)
        report["omega"]=pc.campaign_report()
        check("central citadel conquered after reunion",state()[7]=="0" and state()[3]=="34" and state()[17]=="1")
        check("three shields and core destroyed",state()[8:10]==["1","0"])
    if "-OVSolarisSample" in cmd:
        # The test runner supplies the same read-only sample as the package.
        seed=out/"SaveGames"/"OVSolarisAct3Sample.sav"
        original=seed.read_bytes()
        order("LoadActIIISample")
        record()
        check("sample is a paused guided handover",where()==(9,0) and
              state()[0]=="CampaignGuided" and state()[4:7:2]==["3","1"] and pc.simulation_paused)
        order("MapHunt","MapBreakthrough")
        check("sample can change routes",state()[14]=="14")
        check("sample preserved",seed.read_bytes()==original)
        return
    if "-OVWings" in cmd:
        yield from wings()
        return
    if "-OVSolarisPursuit" in cmd:
        # Replay from an actual C08 handover. Do not grant resources, skip
        # hostile sectors, turn off the director, or synthesize battle wins.
        def travel(to):
            atlas()
            order("MapSector"+str(to),"MapGo")
            for _ in range(150):
                if state()[29]=="0":
                    break
                speed()
                pc.step_simulation(5.)
            record()
            check("travel to "+str(to),state()[3]==str(to) and state()[29]=="0")
            order("MapSector"+str(to))

        def take(to):
            travel(to)
            if state()[21]=="1":
                order("MapConfirm")
            order("MapAttack")
            pc.step_simulation(.1)
            check("tactical entry "+str(to),state()[7]=="1")
            engage(200)
            check("liberated "+str(to),state()[3]==str(to) and state()[7]=="0" and state()[9]=="0")

        if "-OVPursuitFinish" in cmd:
            order("Load")
            check("industrial checkpoint",state()[15]=="1" and state()[3]=="20")
        else:
            order("LoadActIII")
            check("act III resume",where()==(9,0) and state()[4]=="3")
            atlas()
            order("MapEscort","MapBreakthrough","MapHunt")

            travel(4)
            order("MapUpgrade1","MapUpgrade2","MapUpgrade1","MapUpgrade2")
            travel(14)
            take(13)
            yield
            travel(23)
            order("MapFort","MapRail","MapFlak","MapUpgrade0","MapUpgrade1","MapUpgrade0","MapUpgrade1")
            take(20)
            order("MapSector20","MapMine","MapShuttle")
            close()
            last=None
            for minute in range(180):
                if state()[15]=="1" or state()[7]=="1":
                    break
                act("Industry")
                speed()
                for _ in range(6):
                    pc.step_simulation(10.)
                    if pc.simulation_paused:
                        break
                if state()[26]!=last or minute%5==0:
                    last=state()[26]
                    record()
                if minute%8==0:
                    yield
            record()
            check("paid industrial progression with raids",state()[4]=="4" and state()[15]=="1")
            order("Save","Load")
            check("shipyard & dock restored",state()[15]=="1")
        take(27)
        yield
        take(39)
        check("southern gate",state()[3]=="39" and state()[16]=="1" and state()[14]=="36")
        check("shipyard cut off",act("MapSector35") and not act("MapGo"))
        # Rebuild before the command-ship fight. Pay through the actual yard
        # and wait for the real vessel to clear the bay before giving orders.
        close()
        base=u.GameplayStatics.get_all_actors_of_class(world,u.OVBasePresentation)[0]
        yard=next((i for i in range(base.module_count()) if base.order_hull(i,"dreadnought")),None)
        check("order dreadnought",yard is not None)
        hull=base.facility_orders(yard)[-1]
        for i in range(200):
            if base.vessel_phase(hull)==1:
                break
            speed()
            pc.step_simulation(15.)
            if i%20==0:
                record()
                yield
        check("ship built",base.vessel_phase(hull)==1)
        check("clear bay",base.launch_vessel(hull))
        speed()
        for _ in range(120):
            if base.vessel_phase(hull)==3:
                break
            pc.step_simulation(.25)
        if base.vessel_phase(hull)!=3:
            # Reposition surviving escorts clear of the outbound lane using
            # regular navigation orders. Keep any destroyed hulls in place.
            vessel=base.find_vessel(hull)
            bay=vessel.get_actor_location()
            report["launch"]=[base.vessel_phase(hull),str(bay),base.operation_status()]
            for i,ship in enumerate(pc.get_editor_property("ships")):
                if ship==vessel:
                    continue
                pos=ship.get_actor_location()
                if (pos-bay).length()<60000:
                    report["launch"].append([ship.get_editor_property("ship_name"),str(pos)])
                    ship.set_destination(u.Vector(pos.x,pos.y,65000+i*4000))
            flush()
            for _ in range(240):
                if base.vessel_phase(hull)==3: break
                speed()
                pc.step_simulation(.25)
        check("reinforcement in field",base.vessel_phase(hull)==3 and base.find_vessel(hull) is not None)
        take(36)
        check("Krell first",state()[19]=="1" and state()[8]=="0")
        # A live raid takes priority in the objective tracker until resolved.
        check("shipyard or live defense",state()[14]=="35" or (state()[22]!="-1" and state()[14]==state()[22]))
        take(35)
        check("production down",state()[18]=="1")
        check("guided surrender with HQ intact",state()[19:21]==["1","1"] and state()[8]=="1")
        return
    if front:
        order("LoadActIII")
        check("handover bookmark",where()==(9,0) and int(state()[4])==3)
        atlas()
        check("inspect both bypass gates",act("MapSector10") and act("MapSector14"))
        order("MapLogistics")
        check("Vega priority",state()[14]=="20")
        order("MapOffensive")
        check("Helix priority",state()[14]=="27")
        order("MapBreakthrough","MapHunt")
        check("northern supply cut priority",state()[14]=="14")
        jump(14,240)
        check("flank applied",state()[30]=="1")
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
        check("act III blockade cleared",state()[7]=="0" and state()[3]=="13" and state()[6]=="1")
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
        yield from wings()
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
                    check("unrelated tactical retry cannot replace a campaign",
                          not act("ResumeBattle") and state()[0]==mode and int(state()[3])==1)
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
    bookmark=out/"SaveGames"/"AutoSave_CampaignAct3_Start.sav"
    original=bookmark.read_bytes()
    # Keep the early checkpoint usable by -OVResumeBoarding.
    manual=out/"SaveGames"/"OVSolarisManual.sav"
    boarding=manual.read_bytes()
    try:
        order("MapBreakthrough","Save","Load")
        check("late manual save preserves guided operation",state()[0]=="CampaignGuided" and state()[14]=="14")
        check("handover bookmark remains stable",bookmark.read_bytes()==original)
    finally:
        manual.write_bytes(boarding)
    order("LoadActIII")
    check("handover restores earlier Helix directive",state()[14]=="27" and pc.simulation_paused)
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
