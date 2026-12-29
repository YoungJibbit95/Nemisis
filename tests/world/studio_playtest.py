"""Exercise the actual selected executable up to the Studio launch barrier."""
from pathlib import Path
import json
import os
import shutil
import subprocess
import sys
import tempfile


def main(executable, project):
    exe = Path(executable).resolve()
    root = Path(project).resolve()
    ready = "NOVACORE_PLAY_MAP_READY_1 nemisis "
    accepted = "NOVACORE_PLAY_MAP_ACCEPTED_1"

    def command(path):
        return [str(exe), "--map", str(path.resolve()), "--studio-play-v1"]

    def probe(path, cwd, message, valid=False):
        result = subprocess.run(command(path), cwd=cwd, input="CANCEL\n", capture_output=True,
                                text=True, errors="replace", timeout=70)
        assert result.returncode == 1 and accepted not in result.stderr, result
        assert (ready in result.stderr) == valid and message in result.stderr, result.stderr
        print(path.name, result.stderr.strip(), flush=True)

    with tempfile.TemporaryDirectory(prefix="Studio check ") as tmp:
        work = Path(tmp)
        runtime = work / "configs/assets/nemisis_assets.json"
        runtime.parent.mkdir(parents=True)
        shutil.copyfile(root / "configs/assets/nemisis_assets.json", runtime)
        for relative in ("configs/maps/aurelia-study.world.json", "configs/maps/aurelia-reference.world.json", "assets/maps/prototypes/nysa.map"):
            copy = work / Path(relative).name
            shutil.copyfile(root / relative, copy)
            probe(copy, root, "Studio cancelled", True)
            if copy.suffix == ".map":
                # The layout is valid but the runtime has no native model files.
                native = work / "native.map"
                native.write_bytes(copy.read_bytes().split(b"\nstudio-world", 1)[0] + b"\n")
                probe(native, work, "nysa.layer.core")
        room = work / "test room.world.json"
        original = (root / "configs/maps/editor-room.world.json").read_bytes()
        room.write_bytes(original)
        probe(room, work, "Studio cancelled", True)
        invalid = json.loads(original)
        invalid["objects"][1]["id"] = invalid["objects"][0]["id"]
        room.write_text(json.dumps(invalid), encoding="utf-8")
        probe(room, work, invalid["objects"][0]["id"])
        missing = json.loads(original)
        missing["schemaVersion"] = 2
        missing["objects"].append(dict(id="missing-rock", name="Rock", kind="mesh",
                                       position=[4, 0, 0], rotationDegrees=[0, 0, 0],
                                       scale=[1, 1, 1], assetId="env_ph_rock_07"))
        room.write_text(json.dumps(missing), encoding="utf-8")
        probe(room, work, "missing-rock")
        room.write_bytes(original)
        original_catalog = runtime.read_bytes()
        runtime.write_bytes(original_catalog.replace(b"nemisis_core_assets", b"foreign_test_assets"))
        probe(room, work, "expected nemisis_core_assets")
        runtime.write_bytes(original_catalog)
        # A same-size edit with restored mtime after READY must still stop the
        # real child before GameApp starts. Only disposable files are changed.
        for target, old, new, diagnostic in (
            (room, b"editor-room", b"editor-roof", "Map changed"),
            (runtime, b"nemisis_core_assets", b"nemisis_core_assetX", "Catalog changed"),
        ):
            prior = target.read_bytes()
            changed = prior.replace(old, new)
            assert prior != changed and len(prior) == len(changed)
            with subprocess.Popen(command(room), cwd=work, stdin=subprocess.PIPE, stderr=subprocess.PIPE,
                                  stdout=subprocess.PIPE, text=True, errors="replace") as game:
                try:
                    first = game.stderr.readline()
                    assert first.startswith(ready), first
                    stamp = target.stat()
                    target.write_bytes(changed)
                    os.utime(target, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
                    _, err = game.communicate("PLAY\n", timeout=15)
                    assert game.returncode == 1 and diagnostic in err and accepted not in err, err
                    print(target.name, err.strip())
                finally:
                    if game.poll() is None:
                        game.kill()
                    target.write_bytes(prior)
        probe(room, work, "Studio cancelled", True)


if __name__ == "__main__":
    main(*sys.argv[1:])
