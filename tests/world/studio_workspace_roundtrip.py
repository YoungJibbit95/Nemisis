"""Native Studio workspace isolation and real imported character playback.

All interaction uses the real X11 pointer and keyboard; probe data describes
submitted frames, not injected application commands. Software Vulkan only.
"""
import argparse
import hashlib
import json
import pathlib
import re
import struct
import subprocess
import sys
import time

sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
from editor_native_roundtrip import wait_for, window, xdo, click, shortcut, read, equivalent, request_close, camera_events
from studio_native_roundtrip import latest_widgets, widget, press_widget, snapshot
from studio_asset_placement import field, placement_previews

CHARACTER = "chr_a1_stylized_operator_01"


def latest_workspace(log):
    matches = re.findall(r"^NOVACORE_STUDIO_WORKSPACE (\S+) frames=(\d+) objects=(\d+) dirty=([01])$",
                         log.read_text(errors="replace"), re.M)
    return matches[-1] if matches else None


def latest_character(log):
    pattern = (r"^NOVACORE_STUDIO_CHARACTER asset=(\S+) joints=(\d+) clips=(\d+) "
               r"clip=(-?\d+) time=(\S+) deformation=(\d+) vertex_updates=(\d+)$")
    matches = re.findall(pattern, log.read_text(errors="replace"), re.M)
    if not matches:
        return None
    asset, joints, clips, clip, seconds, deformation, updates = matches[-1]
    return {"asset":asset,"joints":int(joints),"clips":int(clips),"clip":int(clip),
            "time":float(seconds),"hash":int(deformation),"updates":int(updates)}


def wait_workspace(log,name,dirty=None):
    def ready():
        state=latest_workspace(log)
        return state if state and state[0]==name and (dirty is None or state[3]==str(int(dirty))) else None
    return wait_for(ready)


def switch(wid,log,name,dirty=None):
    press_widget(wid,log,"workspace."+name)
    return wait_workspace(log,name,dirty)


def glb_hand_joints(path):
    with path.open("rb") as source:
        magic, version, _, size, kind = struct.unpack("<4sIII4s", source.read(20))
        assert (magic, version, kind) == (b"glTF", 2, b"JSON")
        gltf = json.loads(source.read(size))
    joint_nodes = gltf["skins"][0]["joints"]
    return {gltf["nodes"][node]["name"]: index for index, node in enumerate(joint_nodes)
            if gltf["nodes"][node]["name"] in ("hand.R", "hand.L")}


def pose_drag(wid, log, joint, bind, image):
    handle = f"pose-point.{joint}"
    if "skeleton-overlay-off" in latest_widgets(log):
        press_widget(wid, log, "skeleton-overlay-off")
    press_widget(wid, log, handle)
    widget(log, f"joint-inspection.{joint}")
    assert latest_character(log)["hash"] == bind["hash"], "Selecting the hand changed its pose"

    def wait_pose(previous, restored_hash=None):
        def changed():
            pose = latest_character(log)
            if not pose or pose["asset"] != bind["asset"] or pose["updates"] <= previous["updates"]:
                return None
            matches = pose["hash"] != previous["hash"] if restored_hash is None else pose["hash"] == restored_hash
            return pose if matches and pose["clip"] == bind["clip"] else None
        return wait_for(changed)

    def drag(previous, direction, cancel=False):
        x, y, width, height = widget(log, handle)
        cx, cy = round(x + width / 2), round(y + height / 2)
        dx, dy = direction * max(20, round(2 * width)), -direction * max(14, round(1.5 * height))
        xdo("mousemove", "--window", wid, cx, cy)
        xdo("mousedown", 1)
        try:
            time.sleep(0.35)
            xdo("mousemove", "--window", wid, cx + dx, cy + dy)
            moved = wait_pose(previous)
            if cancel:
                shortcut("Escape")
                moved = wait_pose(moved, previous["hash"])
        finally:
            xdo("mouseup", 1)
        # A released drag must stop following the pointer. The second drag
        # must preserve the first pose when Escape restores its starting point.
        xdo("mousemove", "--window", wid, cx + dx + 12, cy + dy)
        time.sleep(0.45)
        assert latest_character(log)["hash"] == moved["hash"], "Pose changed after mouse release"
        return moved

    committed = drag(latest_character(log), 1)
    snapshot(wid, image)
    restored = drag(committed, -1, cancel=True)
    press_widget(wid, log, "animation-bind")
    reset = wait_pose(restored, bind["hash"])
    print(f"Native {latest_workspace(log)[0]} hand drag: joint={joint} bind={bind['hash']} "
          f"held={committed['hash']} cancelled_to={restored['hash']} reset={reset['hash']} "
          f"vertex_updates={reset['updates']}", flush=True)


def session(editor,source,saved,layout,log,workspace,callback):
    with log.open("w",encoding="utf-8") as stream:
        proc=subprocess.Popen([str(editor),"--studio-ui","--studio-probe",
            "--map",str(source),"--save-as",str(saved),"--studio-layout",str(layout),
            "--project-root",".","--asset-manifest","configs/assets/nemisis_assets.json",
            "--workspace",workspace],stdout=stream,stderr=subprocess.STDOUT)
        wid = None
        try:
            def find():
                if proc.poll() is not None:
                    raise RuntimeError("Editor exited before workspace readiness")
                return window("^NovaCore World Editor - Candidate$")
            wid=wait_for(find)
            xdo("windowfocus","--sync",wid)
            wait_for(lambda:"NOVACORE_STUDIO_READY " in log.read_text(errors="replace"))
            wait_workspace(log,workspace)
            callback(wid)
            request_close(wid)
            assert proc.wait(timeout=20)==0
        except Exception:
            if wid and proc.poll() is None:
                try:
                    snapshot(wid, log.with_suffix(".failure.png"))
                except (OSError, subprocess.SubprocessError, AssertionError) as error:
                    print(f"Failure screenshot unavailable: {error}", flush=True)
            print(f"Editor exit status at failure: {proc.poll()}", flush=True)
            print(log.read_text(errors="replace")[-24000:],flush=True)
            raise
        finally:
            if proc.poll() is None:
                proc.terminate()
                try: proc.wait(timeout=5)
                except subprocess.TimeoutExpired: proc.kill(); proc.wait(timeout=5)


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--editor",type=pathlib.Path,required=True)
    p.add_argument("--game",type=pathlib.Path,required=True)
    p.add_argument("--output",type=pathlib.Path,required=True)
    a=p.parse_args()
    editor,game,out=a.editor.resolve(),a.game.resolve(),a.output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    source=pathlib.Path("configs/maps/editor-room.world.json").resolve()
    saved=out/"workspace.world.json"
    reopened=out/"workspace-reopened.world.json"
    layout=out/"studio-layout.ini"
    log=out/"workspace.log"
    original=read(source)
    expected=read(source)
    expected["objects"][1]["position"][0]=-2.75
    asset_source=pathlib.Path("assets/export/gltf/characters/chr_a1_stylized_operator_01.glb")
    asset_digest=hashlib.sha256(asset_source.read_bytes()).hexdigest()
    hands=glb_hand_joints(asset_source)
    game_digest=hashlib.sha256(game.read_bytes()).hexdigest()
    def edit(wid):
        press_widget(wid,log,"object.door-left")
        field(wid,log,"transform.0.door-left",-2.75)
        switch(wid,log,"content",True)
        # Inspect a production instrument and then change the preview resource
        # before arming placement with the deterministic crate fixture.
        for asset_id, image in (("env_nysa_spectrometer_01","content-browser.png"),
                                ("map_cover_crate_01","content-placement-source.png")):
            press_widget(wid,log,"asset-search",field=True)
            shortcut("a","Control_L")
            xdo("type","--delay",35,asset_id)
            press_widget(wid,log,"asset."+asset_id)
            resident=rf"^NOVACORE_STUDIO_ASSET_PREVIEW asset={re.escape(asset_id)} resident=1 vertices=[1-9]\d* indices=[1-9]\d*$"
            wait_for(lambda:re.search(resident,log.read_text(errors="replace"),re.M))
            assert latest_workspace(log)[0]=="content"
            snapshot(wid,out/image)
        shortcut("s","Control_L")
        assert not saved.exists(),"World save leaked into the content workspace"
        press_widget(wid,log,"asset-place")
        state=wait_workspace(log,"world",True)
        assert int(state[2])==len(original["objects"])
        xdo("mousemove","--window",wid,640,400)
        wait_for(lambda:placement_previews(log))
        shortcut("Escape")
        before_camera=len(camera_events(log))
        state=switch(wid,log,"diagnostics",True)
        assert int(state[2])==len(original["objects"])
        widget(log,"diagnostics-sampled")
        press_widget(wid,log,"diagnostics-recording")
        widget(log,"diagnostics-paused")
        press_widget(wid,log,"diagnostics-clear")
        widget(log,"diagnostics-empty")
        press_widget(wid,log,"diagnostics-guide-on")
        widget(log,"diagnostics-guide-off")
        assert "diagnostics-sampled" not in latest_widgets(log)
        press_widget(wid,log,"diagnostics-paused")
        widget(log,"diagnostics-sampled")
        press_widget(wid,log,"diagnostics-guide-off")
        press_widget(wid,log,"diagnostics-resources")
        widget(log,"diagnostics-allocation-data")
        press_widget(wid,log,"diagnostics-project")
        widget(log,"diagnostics-project-map")
        press_widget(wid,log,"diagnostics-frame")
        widget(log,"diagnostics-sampled")
        snapshot(wid,out/"diagnostics.png")
        shortcut("d","Control_L")
        shortcut("Delete")
        shortcut("s","Control_L")
        shortcut("space")
        assert not saved.exists(),"World save leaked into diagnostics"
        assert len(camera_events(log))==before_camera
        switch(wid,log,"character",True)
        press_widget(wid,log,"character-search",field=True)
        xdo("type","--delay",40,CHARACTER)
        press_widget(wid,log,"character.asset."+CHARACTER)
        press_widget(wid,log,"character-load")
        # Upload can finish after the workspace's default operator was reported.
        def loaded_bind():
            pose=latest_character(log)
            return pose if pose and pose["asset"]==CHARACTER and pose["clip"]==-1 else None
        bind=wait_for(loaded_bind)
        assert bind["asset"]==CHARACTER and bind["joints"]>0 and bind["clips"]>=1 and bind["clip"]==-1
        # This authored operator contains seven visible meshes plus four guides.
        # Check what actually reached Vulkan, independently of the CPU pose hash.
        visible = (f"Vulkan mesh resident: studio-character:{CHARACTER} "
                   "primitives=7 vertices=31177 indices=80754")
        assert visible in log.read_text(errors="replace"), "Unexpected operator preview geometry"
        snapshot(wid,out/"character-bind.png")
        pose_drag(wid, log, hands["hand.R"], bind, out/"character-pose.png")
        switch(wid,log,"animation",True)
        pose_drag(wid, log, hands["hand.L"], bind, out/"animation-pose.png")
        press_widget(wid,log,"joint.0")
        widget(log,"joint-inspection")
        press_widget(wid,log,"skeleton-overlay-on")
        widget(log,"skeleton-overlay-off")
        press_widget(wid,log,"skeleton-overlay-off")
        press_widget(wid,log,"animation-loop-on")
        widget(log,"animation-loop-off")
        press_widget(wid,log,"animation-loop-off")
        press_widget(wid,log,"animation-clip")
        press_widget(wid,log,"clip-name."+CHARACTER+"_walk")
        chosen=wait_for(lambda:(c if (c:=latest_character(log)) and c["clip"]>=0 else None))
        x,y,w,h=widget(log,"animation-time")
        click(wid,round(x+w*0.62),round(y+h/2))
        scrub=wait_for(lambda:(c if (c:=latest_character(log)) and c["time"]>0 and
            c["hash"]!=bind["hash"] and c["updates"]>bind["updates"] else None))
        assert scrub["clip"]==chosen["clip"]
        widget(log,"animation-track.3")  # Four real tracks fit in the default 1280 x 800 layout.
        x,y,w,h=widget(log,"animation-track.0")
        click(wid,round(x+w*0.84),round(y+h/2))
        track_pose=wait_for(lambda:(c if (c:=latest_character(log)) and c["time"]>scrub["time"]
                               and c["updates"]>scrub["updates"] else None))
        assert track_pose["clip"]==chosen["clip"]
        snapshot(wid,out/"animation-scrub.png")
        press_widget(wid,log,"animation-play")
        played=wait_for(lambda:(c if (c:=latest_character(log)) and c["time"]!=track_pose["time"] and
            c["updates"]>track_pose["updates"] else None))
        press_widget(wid,log,"animation-play")
        time.sleep(0.7)
        paused=latest_character(log)
        time.sleep(0.6)
        assert latest_character(log)["time"]==paused["time"],"Pause did not stop evaluated playback"
        press_widget(wid,log,"animation-bind")
        reset=wait_for(lambda:(c if (c:=latest_character(log)) and c["clip"]==-1 and c["hash"]==bind["hash"] else None))
        assert reset["updates"]>bind["updates"]
        shortcut("d","Control_L")
        shortcut("Delete")
        shortcut("s","Control_L")
        assert not saved.exists(),"World edit leaked into animation workspace"
        switch(wid,log,"world",True)
        widget(log,"transform.0.door-left")
        xdo("mousemove","--window",wid,640,400)
        time.sleep(0.35)
        shortcut("s","Control_L")
        wait_for(saved.is_file)
        equivalent(read(saved),expected)
        assert len(camera_events(log))==before_camera
        shortcut("z","Control_L")
        shortcut("s","Control_L")
        wait_for(lambda:read(saved)["objects"][1]["position"][0]==original["objects"][1]["position"][0])
        equivalent(read(saved),original)
        shortcut("y","Control_L")
        shortcut("s","Control_L")
        wait_for(lambda:read(saved)["objects"][1]["position"][0]==-2.75)
        equivalent(read(saved),expected)
        snapshot(wid,out/"world-return.png")
    session(editor,source,saved,layout,log,"world",edit)
    assert layout.is_file()
    reopen_log=out/"workspace-reopen.log"
    def reopen(wid):
        widget(reopen_log,"diagnostics-live")
        switch(wid,reopen_log,"world",False)
        press_widget(wid,reopen_log,"object.door-left")
        press_widget(wid,reopen_log,"transform.0.door-left",field=True)
        # A held Tab repeats in Dear ImGui. Send one discrete focus advance.
        xdo("keydown","Tab")
        time.sleep(0.06)
        xdo("keyup","Tab")
        time.sleep(0.35)
        shortcut("a","Control_L")
        changed_y=expected["objects"][1]["position"][1]+0.375
        xdo("type","--delay",90,"--",str(changed_y))
        shortcut("Return")
        xdo("mousemove","--window",wid,640,400)
        time.sleep(0.35)
        shortcut("s","Control_L")
        wait_for(reopened.is_file)
        assert read(reopened)["objects"][1]["position"][1]==changed_y
        shortcut("z","Control_L")
        shortcut("s","Control_L")
        wait_for(lambda:read(reopened)["objects"][1]["position"][1]==expected["objects"][1]["position"][1])
        equivalent(read(reopened),expected)
    session(editor,saved,reopened,layout,reopen_log,"diagnostics",reopen)
    subprocess.run([str(game),"--map",str(reopened),"--check-map"],check=True,timeout=30)
    assert hashlib.sha256(asset_source.read_bytes()).hexdigest()==asset_digest
    assert hashlib.sha256(game.read_bytes()).hexdigest()==game_digest
    for log in out.glob("*.log"):
        assert not re.search(r"Validation Error|ERROR / SPEC|VUID-|X Error of failed request",
                             log.read_text(errors="replace"),re.I),log
    print("Native workspaces: dirty map/history isolation, real imported character deformation, clip scrub/play/pause/bind, joint inspection, layout and CLI reopen passed",flush=True)


if __name__=="__main__":
    main()
