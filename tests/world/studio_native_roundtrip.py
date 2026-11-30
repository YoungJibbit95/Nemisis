"""Real native docked Studio interaction. Widget probes describe submitted
geometry; all interaction uses real X11 pointer and keyboard input.
"""
import argparse
import copy
import hashlib
import pathlib
import re
import subprocess
import sys
import time

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from editor_native_roundtrip import (wait_for, window, xdo, click, shortcut,
                                      read, equivalent, request_close,
                                      camera_events, exercise_camera)


def latest_widgets(log):
    for line in reversed(log.read_text(errors="replace").splitlines()):
        if line.startswith("NOVACORE_STUDIO_WIDGETS "):
            return {item.split("=")[0]: tuple(map(float, item.split("=")[1].split(",")))
                    for item in line.split()[1:]}
    return {}


def widget(log, name):
    return wait_for(lambda: latest_widgets(log).get(name))


def press_widget(wid, log, name, field=False):
    x, y, w, h = widget(log, name)
    assert w > 0 and h > 0 and 0 <= x < 1280 and 0 <= y < 800, (name, x, y, w, h)
    click(wid, round(x + (min(32, w * 0.2) if field else w / 2)), round(y + h / 2))


def snapshot(wid, target):
    subprocess.run(["import", "-window", wid, str(target)], check=True, timeout=15)
    assert target.is_file() and target.stat().st_size > 0


def edit_session(editor, game, source, output, log, layout, screenshot, edit):
    args = [str(editor), "--map", str(source), "--save-as", str(output),
            "--game", str(game), "--studio-ui", "--studio-probe", "--studio-layout", str(layout)]
    with log.open("w", encoding="utf-8") as stream:
        proc = subprocess.Popen(args, stdout=stream, stderr=subprocess.STDOUT)
        try:
            def find_editor():
                if proc.poll() is not None:
                    raise RuntimeError("Studio stopped before opening its window")
                return window("^NovaCore World Editor - Candidate$")
            wid = wait_for(find_editor)
            xdo("windowfocus", "--sync", wid)
            def ready():
                if proc.poll() is not None:
                    raise RuntimeError("Studio stopped before UI submission")
                return re.search(r"^NOVACORE_STUDIO_READY ui_draws=([1-9]\d*) viewport=([^\n]+)$",
                                 log.read_text(errors="replace"), re.M)
            match = wait_for(ready)
            x, y, w, h = map(float, match.group(2).split(","))
            assert w > 200 and h > 200 and x < 640 < x+w and y < 400 < y+h, match.group(0)
            print(match.group(0), flush=True)
            widget(log, "hierarchy-search")
            expected = read(source)
            exercise_camera(wid, log, "space")
            if edit:
                press_widget(wid, log, "hierarchy-search", field=True)
                xdo("type", "--delay", 110, "door")
                def filtered():
                    widgets = latest_widgets(log)
                    return ("object.door-left" in widgets and "object.door-right" in widgets
                            and "object.floor" not in widgets)
                wait_for(filtered)
                before = len(camera_events(log))
                shortcut("space")
                assert len(camera_events(log)) == before, "Studio search lost keyboard ownership"
                shortcut("BackSpace")
                wait_for(filtered)
                press_widget(wid, log, "object.door-left")
                press_widget(wid, log, "transform.0.door-left", field=True)
                shortcut("a", "Control_L")
                xdo("type", "--delay", 120, "--", "-123")
                shortcut("Escape")
                # Cancelled text must not mutate the document or history.
                shortcut("s", "Control_L")
                wait_for(output.is_file)
                equivalent(read(output), expected)
                press_widget(wid, log, "transform.0.door-left", field=True)
                shortcut("a", "Control_L")
                xdo("type", "--delay", 120, "--", "-2.75")
                shortcut("Return")
                expected = copy.deepcopy(expected)
                assert expected["objects"][1]["id"] == "door-left"
                expected["objects"][1]["position"][0] = -2.75
                snapshot(wid, screenshot)
            shortcut("s", "Control_L")
            def expected_saved():
                if not output.is_file():
                    return False
                try:
                    equivalent(read(output),expected)
                    return True
                except (AssertionError, ValueError):
                    return False
            wait_for(expected_saved)
            print("Studio search/inspector/save contract passed" if edit else
                  "Studio reopened map with saved layout; data preserved", flush=True)
            if edit:
                press_widget(wid, log, "play-map")
                def find_game():
                    return window(r"^NEMISIS \| editor-room$")
                child = wait_for(find_game, 90)
                xdo("windowfocus", "--sync", child)
                time.sleep(1)
                shortcut("Escape")
                wait_for(lambda: not find_game(), 30)
                def reaped():
                    match = re.search(r"^NOVACORE_PLAYTEST_EXIT code=(-?\d+)$",
                                      log.read_text(errors="replace"), re.M)
                    if match:
                        assert match.group(1) == "0", match.group(0)
                        return True
                    return False
                wait_for(reaped)
                assert "Authored world loaded: editor-room spawn=spawn" in log.read_text(errors="replace")
                xdo("windowfocus", "--sync", wid)
            request_close(wid)
            assert proc.wait(timeout=20) == 0, "Studio did not shut down cleanly"
            assert "Renderer shutdown" in log.read_text(errors="replace")
        except Exception:
            print(log.read_text(errors="replace")[-16000:], flush=True)
            raise
        finally:
            if proc.poll() is None:
                proc.terminate()
                try:
                    proc.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    proc.kill()
                    proc.wait(timeout=5)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--editor",type=pathlib.Path,required=True)
    parser.add_argument("--game",type=pathlib.Path,required=True)
    parser.add_argument("--output",type=pathlib.Path,required=True)
    args = parser.parse_args()
    editor, game, out = args.editor.resolve(), args.game.resolve(), args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    source = pathlib.Path("configs/maps/editor-room.world.json").resolve()
    saved, reopened = out/"studio-modified.world.json", out/"studio-reopened.world.json"
    layout=out/"personal-studio.ini"
    screenshot=out/"studio-native.png"
    for p in (saved,reopened,layout,screenshot):
        assert not p.exists(), f"Refusing to overwrite existing test output: {p}"
    digest=hashlib.sha256(game.read_bytes()).hexdigest()
    edit_session(editor,game,source,saved,out/"studio-save.log",layout,screenshot,True)
    assert layout.is_file() and layout.stat().st_size > 0 and "[Docking]" in layout.read_text(errors="replace")
    edit_session(editor,game,saved,reopened,out/"studio-reopen.log",layout,screenshot,False)
    equivalent(read(saved),read(reopened))
    subprocess.run([str(game),"--map",str(reopened),"--check-map"],check=True,timeout=30)
    with (out/"studio-game-vulkan.log").open("w",encoding="utf-8") as log:
        subprocess.run([str(game),"--map",str(reopened),"--vulkan-smoke"],stdout=log,stderr=subprocess.STDOUT,
                       check=True,timeout=120)
    assert "Authored Vulkan smoke passed: world=editor-room spawn=spawn" in (out/"studio-game-vulkan.log").read_text(errors="replace")
    for log in out.glob("*.log"):
        assert not re.search(r"Validation Error|ERROR / SPEC|VUID-|X Error of failed request",
                             log.read_text(errors="replace"), re.I), log
    assert hashlib.sha256(game.read_bytes()).hexdigest()==digest
    print("Native docked Studio -> filtered hierarchy -> inspector -> save/reopen -> Play Map passed",flush=True)

if __name__=="__main__":
    main()
