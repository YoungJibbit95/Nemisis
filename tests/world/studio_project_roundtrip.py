"""Edit the selected Nemisis project with real Studio input and play its saved map."""
import argparse
import contextlib
import copy
import pathlib
import re
import subprocess

from studio_asset_placement import (
    equivalent, field, find_editor, latest_widgets, press_widget, read, request_close,
    save, shortcut, snapshot, wait_for, wait_meshes, xdo,
)

GRAPHICS_ERROR = re.compile(r"Validation Error|ERROR / SPEC|VUID-|X Error of failed request")


@contextlib.contextmanager
def session(editor, game, source, target, log):
    args = [editor, "--studio-ui", "--studio-probe", "--map", source,
            "--save-as", target, "--project-root", ".", "--game", game,
            "--asset-manifest", "configs/assets/nemisis_assets.json"]
    with log.open("w", encoding="utf-8") as stream:
        proc = subprocess.Popen(args, stdout=stream, stderr=subprocess.STDOUT)
        try:
            wid = find_editor(proc, log)
            objects = [] if source.suffix == ".map" else read(source)["objects"]
            meshes = [(o.get("assetId", ""), o.get("textureAssetId", ""), o.get("textureTiling", 1))
                      for o in objects if o["kind"] == "mesh" or o.get("textureAssetId")]
            if meshes:
                wait_meshes(log, len(meshes), len(set(meshes)))
            yield wid
            request_close(wid)
            assert proc.wait(timeout=20) == 0
            diagnostics = log.read_text(encoding="utf-8", errors="replace")
            failure = GRAPHICS_ERROR.search(diagnostics)
            assert failure is None, diagnostics[failure.start():failure.start() + 1000]
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.wait(timeout=10)


def save_expected(wid, path, expected):
    def matches(document):
        equivalent(document, expected)
        return True
    save(wid, path, matches)


def filtered_target(log, objects, identity):
    # The target can already be visible before the search. Its row moves
    # while the software renderer processes the queued keystrokes.
    query = identity.lower()
    matches = {"object." + obj["id"] for obj in objects
               if query in obj["id"].lower() or query in obj.get("name", "").lower()}
    visible = {key for key in latest_widgets(log) if key.startswith("object.")}
    return "object." + identity in visible and visible <= matches


def prototype_roundtrip(editor, game, source, out):
    original = source.read_bytes()
    saved, reopened = out / "edited.map", out / "reopened.map"
    log = out / "edit.log"
    with session(editor, game, source, saved, log) as wid:
        press_widget(wid, log, "add-box")
        shortcut("s", "Control_L")
        wait_for(lambda: saved.exists() and saved.read_bytes() != original)
        changed = saved.read_bytes()
        shortcut("z", "Control_L")
        shortcut("s", "Control_L")
        wait_for(lambda: saved.read_bytes() == original)
        shortcut("y", "Control_L")
        shortcut("s", "Control_L")
        wait_for(lambda: saved.read_bytes() == changed)
    with session(editor, game, saved, reopened, out / "reopen.log"):
        shortcut("s", "Control_L")
        wait_for(lambda: reopened.exists() and reopened.read_bytes() == changed)
    for mode in ("--check-map", "--vulkan-smoke"):
        subprocess.run([game, "--map", reopened, mode], check=True, timeout=180)
    assert source.read_bytes() == original


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("editor", "game", "map", "output"):
        parser.add_argument("--" + arg, required=True, type=pathlib.Path)
    args = parser.parse_args()
    editor, game, source = (p.resolve(strict=True) for p in (args.editor, args.game, args.map))
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=False)
    if source.suffix == ".map":
        prototype_roundtrip(editor, game, source, out)
        return
    saved, reopened = (out / name for name in ("edited.world.json", "reopened.world.json"))
    original = read(source)
    edited = copy.deepcopy(original)
    objects = edited["objects"]
    chosen = next((obj for obj in objects if obj["kind"] == "mesh"), objects[0])
    chosen["position"][0] += 0.25
    identity = chosen["id"]
    log = out / "edit.log"
    with session(editor, game, source, saved, log) as wid:
        press_widget(wid, log, "hierarchy-search", field=True)
        xdo("type", "--delay", 70, "--", identity)
        wait_for(lambda: filtered_target(log, objects, identity))
        press_widget(wid, log, "object." + identity)
        field(wid, log, "transform.0." + identity, chosen["position"][0])
        save_expected(wid, saved, edited)
        shortcut("z", "Control_L")
        save_expected(wid, saved, original)
        shortcut("y", "Control_L")
        save_expected(wid, saved, edited)
    with session(editor, game, saved, reopened, out / "reopen.log") as wid:
        save_expected(wid, reopened, edited)
        snapshot(wid, out / "reopened-project.png")
    for option in ("--check-map", "--vulkan-smoke"):
        result = subprocess.run([game, "--map", reopened, option], text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=90)
        (out / (option[2:] + ".log")).write_text(result.stdout, encoding="utf-8")
        assert result.returncode == 0 and not GRAPHICS_ERROR.search(result.stdout), result.stdout[-5000:]
        assert original["id"] in result.stdout, result.stdout[-5000:]
    print(f"Edited {identity}, undid, redid and reopened {original['id']}. Nemisis loaded the saved result.")


if __name__ == "__main__":
    main()
