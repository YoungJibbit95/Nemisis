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
from editor_native_roundtrip import wait_for, window, xdo, click, shortcut, read, equivalent, request_close, camera_events
from studio_native_roundtrip import latest_widgets, widget, press_widget, snapshot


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
    # Mesh diagnostics can put the scale row below the visible Inspector.
    # Scroll over this object's position row, then use the newly reported bounds.
    def visible():
        bounds = latest_widgets(log).get(name)
        # The bottom 22 px of this 1280x800 dock belong to the status bar.
        return bounds and 0 <= bounds[1] + bounds[3] / 2 < 800 - 22

    anchor = "transform.0." + name.split(".", 2)[2]
    if name != anchor and not visible():
        x, y, w, h = widget(log, anchor)
        xdo("mousemove", "--window", wid, round(x + w / 2), round(y + h / 2))
        time.sleep(0.35)
        xdo("click", "--repeat", 2, "--delay", 200, 5)
        time.sleep(0.35)  # Let both wheel events settle before reading the click position.
        wait_for(visible)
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


def reopen(editor, source, output, log, count=2):
    with log.open("w",encoding="utf-8") as stream:
        proc=launch(editor,source,output,stream)
        try:
            wid=find_editor(proc,log)
            wait_meshes(log,count,1)
            save(wid,output,lambda d:len(mesh_objects(d))==count)
            equivalent(read(output),read(source))
            request_close(wid)
            assert proc.wait(timeout=20)==0
        finally:
            if proc.poll() is None:
                proc.terminate()
                try: proc.wait(timeout=5)
                except subprocess.TimeoutExpired: proc.kill(); proc.wait(timeout=5)


def placement_previews(log):
    pattern = r"^NOVACORE_STUDIO_PLACEMENT_PREVIEW asset=map_cover_crate_01 yaw=(\S+) x=(\S+) y=(\S+) z=(\S+)$"
    return [tuple(map(float,m)) for m in re.findall(pattern,log.read_text(errors="replace"),re.M)]


def native_drag(editor, source, out):
    """Real left-button gestures against the central dock, never test commands."""
    saved = out/"grid-drag.world.json"
    log = out/"grid-drag.log"
    original = read(source)
    with log.open("w",encoding="utf-8") as stream:
        proc=launch(editor,source,saved,stream)
        try:
            wid=find_editor(proc,log)
            press_widget(wid,log,"asset-browser")
            press_widget(wid,log,"asset-search",field=True)
            xdo("type","--delay",70,"map_cover_crate_01")
            widget(log,"asset.map_cover_crate_01")
            before_camera=len(camera_events(log))

            def start_drag():
                x,y,w,h=widget(log,"asset.map_cover_crate_01")
                assert w>40 and h>0 and 0<=x<1280 and 0<=y<800
                px,py=round(x+w/2),round(y+h/2)
                xdo("mousemove","--window",wid,px,py)
                time.sleep(0.35)
                xdo("mousedown",1)
                time.sleep(0.35)
                # Cross ImGui's drag threshold while still on the actual row.
                xdo("mousemove","--window",wid,px+16,py)
                time.sleep(0.35)

            def target(x,y):
                xdo("mousemove","--window",wid,x,y)
                time.sleep(0.65)

            def save_fresh():
                previous=saved.stat().st_mtime_ns if saved.is_file() else None
                target(640,400)
                shortcut("s","Control_L")
                wait_for(lambda: saved.is_file() and saved.stat().st_mtime_ns!=previous)
                return read(saved)

            # Moving a pointer out of InputText does not relinquish its
            # keyboard focus. Verify the existing text-editing protection
            # first, then explicitly select the real asset row before saving.
            assert not saved.exists(), "Unexpected initial output"
            target(640,400)
            shortcut("s","Control_L")
            assert not saved.exists(), "Save shortcut escaped asset-search focus"
            press_widget(wid,log,"asset.map_cover_crate_01")
            equivalent(save_fresh(),original)
            # Invalid release onto the asset browser must not create anything,
            # even after a real submitted preview on a valid viewport target.
            try:
                previous=len(placement_previews(log))
                start_drag()
                target(640,400)
                wait_for(lambda:len(placement_previews(log))>previous)
                x,y,w,h=widget(log,"asset-search")
                target(round(x+w/2),round(y+h/2))
            finally:
                xdo("mouseup",1)
            equivalent(save_fresh(),original)

            # Escape while the button is held must stay cancelled even when
            # the pointer returns to the same valid grid point.
            try:
                previous=len(placement_previews(log))
                start_drag()
                target(640,400)
                wait_for(lambda:len(placement_previews(log))>previous)
                shortcut("Escape")
                target(650,410)
                target(640,400)
            finally:
                xdo("mouseup",1)
            equivalent(save_fresh(),original)

            # Successful native drag. Capture held preview as visual evidence;
            # assert the serialized document only changes after release.
            try:
                previous=len(placement_previews(log))
                start_drag()
                target(640,400)
                wait_for(lambda:len(placement_previews(log))>previous)
                held=placement_previews(log)[-1]
                snapshot(wid,out/"grid-drag-held-preview.png")
                previous=saved.stat().st_mtime_ns
                shortcut("s","Control_L")
                assert saved.stat().st_mtime_ns==previous,"Save shortcut escaped active drag"
                # Camera activation must not steal this pointer gesture.
                xdo("keydown","space")
                time.sleep(0.35)
                assert len(camera_events(log))==before_camera
            finally:
                xdo("mouseup",1)
                xdo("keyup","space")
            wait_meshes(log,1,1)
            placed=save_fresh()
            assert placed["schemaVersion"]==2 and len(mesh_objects(placed))==1
            instance=mesh_objects(placed)[0]
            assert instance["assetId"]=="map_cover_crate_01"
            assert instance["rotationDegrees"]==[0,0,0] and instance["scale"]==[1,1,1]
            assert held[0]==0 and all(abs(a-b)<1e-5 for a,b in zip(held[1:],instance["position"]))
            assert all(abs(v*4-round(v*4))<1e-5 for v in (instance["position"][0],instance["position"][2]))
            equivalent({"schemaVersion":original["schemaVersion"],"id":placed["id"],
                        "objects":[o for o in placed["objects"] if o["kind"]!="mesh"]},original)
            # One drag == one undo; redo restores the exact identity and TRS.
            shortcut("z","Control_L")
            equivalent(save_fresh(),original)
            shortcut("y","Control_L")
            equivalent(save_fresh(),placed)
            assert len(camera_events(log))==before_camera
            snapshot(wid,out/"grid-drag-committed.png")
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
    reopened=out/"grid-drag-reopened.world.json"
    reopen(editor,saved,reopened,out/"grid-drag-reopen.log",count=1)
    print("Native drag, invalid release, Escape, shortcut isolation and one-step undo/redo passed",flush=True)
    return reopened


def native_surface(editor, out, pivot_height):
    """Use actual menus and a raised authored box; compare the visible
    submitted preview transform with saved TRS and exact centre ray."""
    source=out/"surface-placement.source.world.json"
    saved=out/"surface-placement.world.json"
    log=out/"surface-placement.log"
    initial={"schemaVersion":1,"id":"surface-placement","objects":[
        {"id":"floor","name":"Floor","kind":"box","position":[0,-0.15,0],
         "halfExtents":[5,0.15,5],"blocksMovement":True},
        {"id":"raised","name":"Raised support","kind":"box","position":[1.7,1.75,-2.33],
         "halfExtents":[2,0.25,2],"blocksMovement":True},
        {"id":"spawn","name":"Spawn","kind":"marker","position":[-4,0,4],"markerType":"spawn"}]}
    source.write_text(json.dumps(initial),encoding="utf-8")
    with log.open("w",encoding="utf-8") as stream:
        proc=launch(editor,source,saved,stream)
        try:
            wid=find_editor(proc,log)
            press_widget(wid,log,"placement-menu")
            press_widget(wid,log,"placement-surface")
            press_widget(wid,log,"placement-menu")
            press_widget(wid,log,"placement-rotate-right")
            press_widget(wid,log,"asset-browser")
            press_widget(wid,log,"asset-search",field=True)
            xdo("type","--delay",70,"map_cover_crate_01")
            press_widget(wid,log,"asset.map_cover_crate_01")
            press_widget(wid,log,"asset-place")
            xdo("mousemove","--window",wid,640,400)
            # Actual submitted resource draw; no injected preview or test-only
            # transform setters. The original click path now previews as well.
            wait_for(lambda:placement_previews(log))
            preview=placement_previews(log)[-1]
            yaw,pitch=map(math.radians,(-36,-25))
            t=(2-7)/math.sin(pitch)
            expected=(8+t*math.sin(yaw)*math.cos(pitch),2+pivot_height,
                      -11+t*math.cos(yaw)*math.cos(pitch))
            assert preview[0]==15,preview
            assert all(abs(a-b)<1e-3 for a,b in zip(preview[1:],expected)),(preview,expected)
            snapshot(wid,out/"surface-held-preview.png")
            assert not saved.exists()
            click(wid,640,400)
            wait_meshes(log,1,1)
            save(wid,saved,lambda d:len(mesh_objects(d))==1)
            placed=read(saved)
            obj=mesh_objects(placed)[0]
            assert placed["schemaVersion"]==2 and obj["assetId"]=="map_cover_crate_01"
            assert obj["rotationDegrees"]==[0,15,0] and obj["scale"]==[1,1,1]
            assert all(abs(a-b)<1e-5 for a,b in zip(preview[1:],obj["position"]))
            equivalent({"schemaVersion":1,"id":placed["id"],
                        "objects":[o for o in placed["objects"] if o["kind"]!="mesh"]},initial)
            shortcut("z","Control_L")
            save(wid,saved,lambda d:len(mesh_objects(d))==0)
            equivalent(read(saved),initial)
            shortcut("y","Control_L")
            save(wid,saved,lambda d:len(mesh_objects(d))==1)
            equivalent(read(saved),placed)
            snapshot(wid,out/"surface-committed.png")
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
    reopened=out/"surface-placement-reopened.world.json"
    reopen(editor,saved,reopened,out/"surface-reopen.log",count=1)
    print("Native horizontal surface, stepped yaw, submitted preview/TRS parity and undo/redo passed",flush=True)
    return reopened


def native_gizmos(editor, out):
    """Drive the real projected handles, not test commands or inspector fields."""
    source=out/"gizmo.source.world.json"
    saved=out/"gizmo.world.json"
    log=out/"gizmo.log"
    initial={"schemaVersion":2,"id":"gizmo","objects":[
        {"id":"floor","name":"Floor","kind":"box","position":[0,-0.15,0],
         "halfExtents":[5,0.15,5],"blocksMovement":True},
        {"id":"crate","name":"Crate","kind":"mesh","assetId":"map_cover_crate_01",
         "position":[0,1,0],"rotationDegrees":[0,0,0],"scale":[1,1,1]},
        {"id":"spawn","name":"Spawn","kind":"marker","position":[-4,0,-4],"markerType":"spawn"}]}
    source.write_text(json.dumps(initial),encoding="utf-8")
    # Independent projection of the documented initial camera. All screen
    # coordinates are in the same 1280x800 framebuffer used by the renderer.
    yaw,pitch=map(math.radians,(-36,-25))
    forward=(math.sin(yaw)*math.cos(pitch),math.sin(pitch),math.cos(yaw)*math.cos(pitch))
    right=(-math.cos(yaw),0,math.sin(yaw))
    up=(-math.sin(yaw)*math.sin(pitch),math.cos(pitch),-math.cos(yaw)*math.sin(pitch))
    eye=(8,7,-11)
    vertical=math.tan(math.radians(65/2))
    horizontal=vertical*1280/800
    def dot(a,b): return sum(x*y for x,y in zip(a,b))
    def sub(a,b): return tuple(x-y for x,y in zip(a,b))
    def add(a,b,k=1): return tuple(x+k*y for x,y in zip(a,b))
    def project(p):
        d=sub(p,eye); z=dot(d,forward)
        return (640*(1+dot(d,right)/(z*horizontal)),400*(1-dot(d,up)/(z*vertical)))
    def radius(p): return max(0.2,min(50,dot(sub(p,eye),forward)*vertical*150/800))
    def mesh(doc): return next(o for o in doc["objects"] if o["id"]=="crate")
    with log.open("w",encoding="utf-8") as stream:
        proc=launch(editor,source,saved,stream)
        try:
            wid=find_editor(proc,log)
            wait_meshes(log,1,1)
            press_widget(wid,log,"object.crate")
            wait_for(lambda:"transform.0.crate" in latest_widgets(log))
            before_camera=len(camera_events(log))
            def move(p):
                xdo("mousemove","--window",wid,round(p[0]),round(p[1]))
                time.sleep(0.35)
            def fresh():
                previous=saved.stat().st_mtime_ns if saved.is_file() else None
                shortcut("s","Control_L")
                wait_for(lambda:saved.is_file() and saved.stat().st_mtime_ns!=previous)
                return read(saved)
            def drag(start,end,cancel=False):
                move(start)
                xdo("mousedown",1)
                try:
                    time.sleep(0.35)
                    move(end)
                    if cancel:
                        previous=saved.stat().st_mtime_ns
                        shortcut("s","Control_L")
                        assert saved.stat().st_mtime_ns==previous,"Save escaped gizmo capture"
                        shortcut("space")
                        assert len(camera_events(log))==before_camera
                        shortcut("Escape")
                finally:
                    xdo("mouseup",1)
                time.sleep(0.35)
            equivalent(fresh(),initial)
            shortcut("w")
            center=project((0,1,0))
            end=project((radius((0,1,0)),1,0))
            target=add(end,sub(end,center),0.6)
            drag(end,target,True)
            equivalent(fresh(),initial)
            drag(end,target)
            moved=fresh()
            assert mesh(moved)["position"]==[1,1,0],mesh(moved)
            assert mesh(moved)["rotationDegrees"]==[0,0,0]
            shortcut("z","Control_L")
            equivalent(fresh(),initial)
            shortcut("y","Control_L")
            equivalent(fresh(),moved)
            snapshot(wid,out/"gizmo-translate.png")
            shortcut("e")
            p=(1,1,0); r=radius(p)
            def yaw_point(degrees):
                a=math.radians(degrees)
                return project((p[0]+r*math.sin(a),p[1],p[2]+r*math.cos(a)))
            # 330 degrees is separated from the other two projected rings;
            # a signed +45 degree ray-plane sweep crosses 0 cleanly.
            drag(yaw_point(330),yaw_point(375))
            rotated=fresh()
            assert all(abs(a-b)<1e-4 for a,b in zip(mesh(rotated)["rotationDegrees"],[0,45,0])),mesh(rotated)
            assert mesh(rotated)["position"]==[1,1,0]
            shortcut("z","Control_L")
            equivalent(fresh(),moved)
            shortcut("y","Control_L")
            equivalent(fresh(),rotated)
            snapshot(wid,out/"gizmo-rotate.png")
            shortcut("r")
            center=project(p)
            drag(center,add(center,(35,-35)))
            scaled=fresh()
            assert all(abs(v-1.5)<1e-4 for v in mesh(scaled)["scale"]),mesh(scaled)
            assert mesh(scaled)["id"]=="crate"
            assert all(abs(a-b)<1e-4 for a,b in zip(mesh(scaled)["rotationDegrees"],[0,45,0]))
            shortcut("z","Control_L")
            equivalent(fresh(),rotated)
            shortcut("y","Control_L")
            equivalent(fresh(),scaled)
            assert len(camera_events(log))==before_camera
            snapshot(wid,out/"gizmo-scale.png")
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
    reopened=out/"gizmo-reopened.world.json"
    reopen(editor,saved,reopened,out/"gizmo-reopen.log",count=1)
    print("Real native transform gizmos: translate, yaw, uniform scale, capture, Escape, one-step history and reopen passed",flush=True)
    return reopened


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
    dragged=native_drag(editor,original,out)
    surface=native_surface(editor,out,mesh_objects(read(dragged))[0]["position"][1])
    transformed=native_gizmos(editor,out)
    result=subprocess.run([str(game),"--map",str(transformed),"--check-map"],check=True,
                          capture_output=True,text=True,timeout=30)
    assert "meshes=1 mesh_assets=1" in result.stdout,result.stdout
    result=subprocess.run([str(game),"--map",str(surface),"--check-map"],check=True,
                          capture_output=True,text=True,timeout=30)
    assert "meshes=1 mesh_assets=1" in result.stdout,result.stdout
    result=subprocess.run([str(game),"--map",str(dragged),"--check-map"],check=True,
                          capture_output=True,text=True,timeout=30)
    assert "meshes=1 mesh_assets=1" in result.stdout,result.stdout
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
