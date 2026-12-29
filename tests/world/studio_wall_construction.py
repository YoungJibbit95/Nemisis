"""Real native construction-tool input and authored-map runtime acceptance."""
import argparse
import hashlib
import json
import pathlib
import re
import subprocess
import sys
import time

sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
from editor_native_roundtrip import wait_for, window, xdo, click, shortcut, read, equivalent, request_close
from studio_native_roundtrip import press_widget, latest_widgets, snapshot


def run_session(editor,source,saved,log,callback):
    with log.open("w",encoding="utf-8") as stream:
        proc=subprocess.Popen([str(editor),"--studio-ui","--studio-probe","--map",str(source),
            "--save-as",str(saved),"--project-root",".","--asset-manifest","configs/assets/nemisis_assets.json"],
            stdout=stream,stderr=subprocess.STDOUT)
        try:
            def find():
                if proc.poll() is not None:
                    raise RuntimeError("Editor exited before construction")
                return window("^NovaCore World Editor - Candidate$")
            wid=wait_for(find)
            xdo("windowfocus","--sync",wid)
            wait_for(lambda:"NOVACORE_STUDIO_READY " in log.read_text(errors="replace"))
            callback(wid)
            request_close(wid)
            assert proc.wait(timeout=20)==0
        except Exception:
            print(log.read_text(errors="replace")[-20000:],flush=True)
            raise
        finally:
            if proc.poll() is None:
                proc.terminate()
                try: proc.wait(timeout=5)
                except subprocess.TimeoutExpired: proc.kill(); proc.wait(timeout=5)


def fresh_save(saved):
    previous=saved.stat().st_mtime_ns if saved.is_file() else None
    shortcut("s","Control_L")
    wait_for(lambda:saved.is_file() and saved.stat().st_mtime_ns!=previous)
    return read(saved)


def native_room(editor,game,out):
    source,saved,reopened=(out/name for name in ("room.source.world.json","room.world.json","room.reopened.world.json"))
    initial={"schemaVersion":1,"id":"room-construction","objects":[
        {"id":"spawn","name":"Spawn","kind":"marker","position":[0,0,1],"markerType":"spawn"}]}
    source.write_text(json.dumps(initial),encoding="utf-8")
    log=out/"room.log"
    # Same initial camera as wall test. Snapped corners (-2,0,-1), (2,0,3).
    start,end=(729,418),(511,403)
    expected={
        "Room floor":([0,-0.1,1],[2,0.1,2]),
        "Room left wall":([-1.875,1.5,1],[0.125,1.5,1.75]),
        "Room right wall":([1.875,1.5,1],[0.125,1.5,1.75]),
        "Room rear wall":([0,1.5,2.875],[2,1.5,0.125]),
        "Door left wall":([-1.3,1.5,-0.875],[0.7,1.5,0.125]),
        "Door right wall":([1.3,1.5,-0.875],[0.7,1.5,0.125]),
        "Door lintel":([0,2.6,-0.875],[0.6,0.4,0.125])}
    def near(a,b):
        return len(a)==len(b) and all(abs(x-y)<0.0001 for x,y in zip(a,b))
    def edit(wid):
        press_widget(wid,log,"construction-menu")
        press_widget(wid,log,"construction-room")
        # Let the popup release mouse capture before sending the first
        # button edge. X11 can otherwise deliver move and down in one frame.
        def room_ready():
            controls=latest_widgets(log)
            return "construction-menu" in controls and controls.get("placement-menu")
        toolbar=wait_for(room_ready)
        xdo("mousemove","--window",wid,*start)
        time.sleep(0.5)
        click(wid,*start)
        # The room readout between Construction and Placement expands
        # when the first corner is set. Check the transition, not pixel values.
        def corner_set():
            placement=room_ready()
            return placement and placement[0]>toolbar[0]
        wait_for(corner_set)
        xdo("mousemove","--window",wid,*end)
        time.sleep(0.5)
        snapshot(wid,out/"room-preview.png")
        equivalent(fresh_save(saved),initial)
        xdo("mousemove","--window",wid,*end)
        click(wid,*end)
        built=fresh_save(saved)
        assert built["schemaVersion"]==1 and len(built["objects"])==8,built
        boxes=built["objects"][1:]
        assert {box["name"] for box in boxes}==set(expected),boxes
        assert len({box["id"] for box in built["objects"]})==8
        for box in boxes:
            pos,ext=expected[box["name"]]
            assert box["kind"]=="box" and box["blocksMovement"] and near(box["position"],pos) and near(box["halfExtents"],ext),box
        shortcut("Escape")
        shortcut("z","Control_L")
        equivalent(fresh_save(saved),initial)
        shortcut("y","Control_L")
        equivalent(fresh_save(saved),built)
        snapshot(wid,out/"room-committed.png")
    run_session(editor,source,saved,log,edit)
    run_session(editor,saved,reopened,out/"room-reopen.log",lambda wid:equivalent(fresh_save(reopened),read(saved)))
    checked=subprocess.run([str(game),"--map",str(reopened),"--check-map"],check=True,capture_output=True,text=True,timeout=30)
    assert "boxes=7" in checked.stdout,checked.stdout
    print("Native room preview, seven blocking parts, single undo, redo, stable IDs and game map validation passed",flush=True)


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--editor",type=pathlib.Path,required=True)
    p.add_argument("--game",type=pathlib.Path,required=True)
    p.add_argument("--output",type=pathlib.Path,required=True)
    a=p.parse_args()
    editor,game,out=a.editor.resolve(),a.game.resolve(),a.output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    source,saved,reopened=(out/name for name in ("construction.source.world.json","construction.world.json","construction.reopened.world.json"))
    initial={"schemaVersion":1,"id":"construction","objects":[
        {"id":"floor","name":"Floor","kind":"box","position":[0,-0.15,0],"halfExtents":[5,0.15,5],"blocksMovement":True},
        {"id":"spawn","name":"Spawn","kind":"marker","position":[-3,0,-3],"markerType":"spawn"}]}
    source.write_text(json.dumps(initial),encoding="utf-8")
    log=out/"construction.log"
    # Initial camera (8,7,-11), yaw -36, pitch -25, FOV 65; project
    # exact ground endpoints (-1,0,1) and (3,0,1) to rounded framebuffer
    # positions. Quantization must restore the exact 0.25 m grid points.
    start,end=(649,400),(509,444)
    def edit(wid):
        def arm():
            press_widget(wid,log,"construction-menu")
            press_widget(wid,log,"construction-wall")
            # As for rooms, let the popup release mouse capture before clicking.
            def wall_ready():
                controls=latest_widgets(log)
                return "construction-menu" in controls and "placement-menu" in controls and "construction-wall" not in controls
            wait_for(wall_ready)
            xdo("mousemove","--window",wid,*start)
            time.sleep(0.5)
        arm()
        click(wid,*start)
        xdo("mousemove","--window",wid,*end)
        time.sleep(0.5)
        snapshot(wid,out/"wall-preview.png")
        equivalent(fresh_save(saved),initial)
        shortcut("Escape")
        equivalent(fresh_save(saved),initial)
        arm()
        click(wid,*start)
        # Invalid zero-length second click must not commit anything.
        click(wid,*start)
        equivalent(fresh_save(saved),initial)
        xdo("mousemove","--window",wid,*end)
        time.sleep(0.5)
        click(wid,*end)
        built=fresh_save(saved)
        assert built["schemaVersion"]==1 and len(built["objects"])==3
        wall=built["objects"][-1]
        assert wall["kind"]=="box" and wall["name"]=="Wall" and wall["blocksMovement"]
        assert wall["position"]==[1,1.5,1] and wall["halfExtents"]==[2,1.5,0.125],wall
        assert wall["id"] not in {"floor","spawn"}
        equivalent({"schemaVersion":1,"id":built["id"],"objects":built["objects"][:-1]},initial)
        shortcut("Escape")
        shortcut("z","Control_L")
        equivalent(fresh_save(saved),initial)
        shortcut("y","Control_L")
        equivalent(fresh_save(saved),built)
        snapshot(wid,out/"wall-committed.png")
    digest=hashlib.sha256(game.read_bytes()).hexdigest()
    run_session(editor,source,saved,log,edit)
    def reopen(wid):
        equivalent(fresh_save(reopened),read(saved))
    run_session(editor,saved,reopened,out/"construction-reopen.log",reopen)
    checked=subprocess.run([str(game),"--map",str(reopened),"--check-map"],check=True,capture_output=True,text=True,timeout=30)
    assert "boxes=2" in checked.stdout and "meshes=0 mesh_assets=0" in checked.stdout,checked.stdout
    with (out/"construction-game-vulkan.log").open("w",encoding="utf-8") as stream:
        subprocess.run([str(game),"--map",str(reopened),"--vulkan-smoke"],stdout=stream,stderr=subprocess.STDOUT,check=True,timeout=120)
    assert re.search(r"Authored Vulkan smoke passed: world=construction spawn=spawn .*colliders=2 authored_meshes=0 mesh_assets=0",
        (out/"construction-game-vulkan.log").read_text(errors="replace"))
    native_room(editor,game,out)
    for log in out.glob("*.log"):
        assert not re.search(r"Validation Error|ERROR / SPEC|VUID-|X Error of failed request",log.read_text(errors="replace"),re.I),log
    assert hashlib.sha256(game.read_bytes()).hexdigest()==digest
    print("Native two-click wall, preview isolation, cancellation, exact bounds, history, reopen and game Vulkan load passed",flush=True)

if __name__=="__main__":
    main()
