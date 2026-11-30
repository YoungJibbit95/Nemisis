"""Exercise actual authored static GLB placement, TRS, history and runtime.

Use the existing project's cooked asset; no test-only command injection.
The renderer is software Vulkan, not physical GPU/visual acceptance.
"""
import argparse
import hashlib
import json
import math
import pathlib
import re
import subprocess
import sys
import time

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from editor_native_roundtrip import wait_for, window, xdo, click, shortcut, read, equivalent, request_close
from studio_native_roundtrip import latest_widgets, press_widget, snapshot


def wait_meshes(log, instances, resources):
    marker = f"NOVACORE_STUDIO_MAP_MESHES instances={instances} resources={resources}"
    return wait_for(lambda: marker in log.read_text(errors="replace"))


def launch(editor, source, output, log):
    return subprocess.Popen([str(editor),"--studio-ui","--studio-probe",
        "--map",str(source),"--save-as",str(output),"--project-root",".",
        "--asset-manifest","configs/assets/nemisis_assets.json"],stdout=log,stderr=subprocess.STDOUT)


def find_editor(proc, log):
    def live():
        if proc.poll() is not None:
            raise RuntimeError("Editor exited during placement")
        return window("^NovaCore World Editor - Candidate$")
    wid=wait_for(live)
    xdo("windowfocus","--sync",wid)
    wait_for(lambda:"NOVACORE_STUDIO_READY " in log.read_text(errors="replace"))
    return wid


def field(wid, log, name, value):
    press_widget(wid,log,name,field=True)
    shortcut("a","Control_L")
    xdo("type","--delay",100,"--",str(value))
    shortcut("Return")


def save(wid, path, predicate):
    shortcut("s","Control_L")
    def valid():
        if not path.is_file():
            return False
        try:
            return predicate(read(path))
        except (ValueError, AssertionError, KeyError, IndexError):
            return False
    wait_for(valid)


def mesh_objects(doc):
    return [o for o in doc["objects"] if o["kind"]=="mesh"]


def edit(editor, source, saved, log, screenshot):
    with log.open("w",encoding="utf-8") as stream:
        proc=launch(editor,source,saved,stream)
        try:
            wid=find_editor(proc,log)
            press_widget(wid,log,"asset-browser")
            press_widget(wid,log,"asset-search",field=True)
            xdo("type","--delay",70,"map_cover_crate_01")
            press_widget(wid,log,"asset.map_cover_crate_01")
            press_widget(wid,log,"asset-place")
            # The real 1280x800 central dock lies over this construction ray.
            xdo("mousemove","--window",wid,640,400)
            time.sleep(0.35)
            click(wid,640,400)
            wait_meshes(log,1,1)
            save(wid,saved,lambda d:d["schemaVersion"]==2 and len(mesh_objects(d))==1)
            doc=read(saved)
            first=mesh_objects(doc)[0]
            assert first["assetId"]=="map_cover_crate_01"
            assert first["rotationDegrees"]==[0,0,0] and first["scale"]==[1,1,1]
            assert all(abs(v*4-round(v*4))<1e-5 for v in (first["position"][0],first["position"][2]))
            identity=first["id"]
            field(wid,log,"transform.4."+identity,45)
            field(wid,log,"transform.6."+identity,1.5)
            save(wid,saved,lambda d:mesh_objects(d)[0]["rotationDegrees"][1]==45 and
                                      mesh_objects(d)[0]["scale"][0]==1.5)
            shortcut("d","Control_L")
            wait_meshes(log,2,1)
            save(wid,saved,lambda d:len(mesh_objects(d))==2)
            duplicate=read(saved)
            a,b=mesh_objects(duplicate)
            assert a["id"]!=b["id"] and a["assetId"]==b["assetId"]
            assert a["rotationDegrees"]==b["rotationDegrees"]==[0,45,0]
            assert a["scale"]==b["scale"]==[1.5,1,1]
            assert abs(b["position"][0]-a["position"][0]-0.25)<1e-5
            old=read(source)
            equivalent({"schemaVersion":old["schemaVersion"],"id":duplicate["id"],
                        "objects":[o for o in duplicate["objects"] if o["kind"]!="mesh"]},old)
            shortcut("z","Control_L")
            save(wid,saved,lambda d:len(mesh_objects(d))==1)
            shortcut("y","Control_L")
            save(wid,saved,lambda d:len(mesh_objects(d))==2)
            equivalent(read(saved),duplicate)
            snapshot(wid,screenshot)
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


def reopen(editor, source, output, log):
    with log.open("w",encoding="utf-8") as stream:
        proc=launch(editor,source,output,stream)
        try:
            wid=find_editor(proc,log)
            wait_meshes(log,2,1)
            save(wid,output,lambda d:len(mesh_objects(d))==2)
            equivalent(read(output),read(source))
            request_close(wid)
            assert proc.wait(timeout=20)==0
        finally:
            if proc.poll() is None:
                proc.terminate()
                try: proc.wait(timeout=5)
                except subprocess.TimeoutExpired: proc.kill(); proc.wait(timeout=5)


def native_picking(editor, out):
    # Known initial Studio camera and the actual crate core (bottom-centred,
    # 1.2 x 1.2 x 1.0 m). Its interior centre lies on the framebuffer ray.
    # No test-only event injection; select with the real X11 pointer.
    yaw, pitch = map(math.radians, (-36, -25))
    forward = (math.sin(yaw)*math.cos(pitch), math.sin(pitch),
               math.cos(yaw)*math.cos(pitch))
    eye = (8, 7, -11)

    def position(distance, height):
        p = [round(a + distance*b, 6) for a,b in zip(eye,forward)]
        p[1] -= height
        return p

    far = {"id":"far","name":"Far crate","kind":"mesh",
           "assetId":"map_cover_crate_01","position":position(14,0.5),
           "rotationDegrees":[0,0,0],"scale":[1,1,1]}
    front = {"id":"front","name":"Front crate","kind":"mesh",
             "assetId":"map_cover_crate_01","position":position(10,0.65),
             "rotationDegrees":[0,45,0],"scale":[1.5,1.3,0.75]}
    blocker = {"id":"blocker","name":"Occluding box","kind":"box",
               "position":position(6,0),"halfExtents":[0.8,0.8,0.8],
               "blocksMovement":True}
    for blocked in (False,True):
        name = "mesh-pick-occluded" if blocked else "mesh-pick-direct"
        source, saved = out/(name+".source.world.json"), out/(name+".world.json")
        log = out/(name+".log")
        objects = [far,front] + ([blocker] if blocked else [])
        source.write_text(json.dumps({"schemaVersion":2,"id":name,"objects":objects}),
                          encoding="utf-8")
        with log.open("w",encoding="utf-8") as stream:
            proc=launch(editor,source,saved,stream)
            try:
                wid=find_editor(proc,log)
                wait_meshes(log,2,1)
                press_widget(wid,log,"object.far")
                wait_for(lambda: "transform.0.far" in latest_widgets(log))
                # Allow dock hover and pointer capture to settle before the
                # native button-down edge, as in the placement test above.
                # Keep the exact centre ray shared by the three objects.
                xdo("mousemove","--window",wid,640,400)
                time.sleep(0.35)
                click(wid,640,400)
                expected="blocker" if blocked else "front"
                wait_for(lambda: "transform.0."+expected in latest_widgets(log)
                         and "transform.0.far" not in latest_widgets(log))
                if not blocked:
                    # Prove the viewport selection drives the real inspector,
                    # not merely an incidental render or hierarchy highlight.
                    field(wid,log,"transform.4.front",60)
                    save(wid,saved,lambda d: d["objects"][1]["rotationDegrees"][1]==60)
                    expected_doc=read(source)
                    expected_doc["objects"][1]["rotationDegrees"][1]=60
                    equivalent(read(saved),expected_doc)
                else:
                    save(wid,saved,lambda d:len(d["objects"])==3)
                    equivalent(read(saved),read(source))
                snapshot(wid,out/(name+".png"))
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
    print("Real viewport picking, nearest transformed crate, inspector and box occlusion passed",flush=True)


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--editor",type=pathlib.Path,required=True)
    p.add_argument("--game",type=pathlib.Path,required=True)
    p.add_argument("--output",type=pathlib.Path,required=True)
    a=p.parse_args()
    editor,game,out=a.editor.resolve(),a.game.resolve(),a.output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    original=pathlib.Path("configs/maps/editor-room.world.json").resolve()
    saved,reopened=out/"static-meshes.world.json",out/"reopened.world.json"
    screenshot=out/"static-mesh-placement.png"
    assert not any(f.exists() for f in (saved,reopened,screenshot))
    digest=hashlib.sha256(game.read_bytes()).hexdigest()
    edit(editor,original,saved,out/"placement.log",screenshot)
    reopen(editor,saved,reopened,out/"reopen.log")
    native_picking(editor,out)
    result=subprocess.run([str(game),"--map",str(reopened),"--check-map"],check=True,
                          capture_output=True,text=True,timeout=30)
    assert "meshes=2 mesh_assets=1" in result.stdout,result.stdout
    with (out/"game-vulkan.log").open("w",encoding="utf-8") as log:
        subprocess.run([str(game),"--map",str(reopened),"--vulkan-smoke"],
                       stdout=log,stderr=subprocess.STDOUT,check=True,timeout=120)
    assert re.search(r"Authored Vulkan smoke passed: world=editor-room spawn=spawn .*colliders=6 authored_meshes=2 mesh_assets=1",
                     (out/"game-vulkan.log").read_text(errors="replace"))
    for log in out.glob("*.log"):
        assert not re.search(r"Validation Error|ERROR / SPEC|VUID-|X Error of failed request",
                             log.read_text(errors="replace"),re.I),log
    assert hashlib.sha256(game.read_bytes()).hexdigest()==digest
    print("Real static GLB placement, shared resources, TRS/history, reopen and runtime parity passed",flush=True)


if __name__=="__main__":
    main()
