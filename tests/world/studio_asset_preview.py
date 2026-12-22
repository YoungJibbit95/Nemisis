"""Exercise real catalog previews over both empty and populated Studio projects.
The preview must not modify the authored map or game executable.
"""
import argparse
import pathlib
import re
import subprocess
import sys

sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
from editor_native_roundtrip import wait_for, window, xdo, shortcut, read, equivalent, request_close
from studio_native_roundtrip import latest_widgets, press_widget, snapshot


def returned_to_map(log):
    widgets = latest_widgets(log)
    return "toolbar-save" in widgets and "asset-return" not in widgets


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--editor",type=pathlib.Path,required=True)
    parser.add_argument("--output",type=pathlib.Path,required=True)
    args=parser.parse_args()
    preview(args.editor, args.output, "editor-room", "map_cover_crate_01", "crate", 0, 0)
    preview(args.editor, args.output / "yard", "nysa-material-yard", "env_ph_potted_plant_04", "plant", 26, 25)
    preview(args.editor, args.output / "depot", "nysa-field-depot", "env_ph_quiver_tree_01", "tree", 17, 16)
    preview(args.editor, args.output / "lab", "nysa-signal-lab", "prop_mint_server_rack", "rack", 16, 16)
    preview(args.editor, args.output / "cabin", "cedarwatch-cabin", "env_sc_cedarwatch_cabin", "cabin", 19, 3)
    preview(args.editor, args.output / "grove", "cedarwatch-clearing", "prop_mint_quaking_aspen", "aspen", 55, 14)


def preview(editor, output, world, asset, label, instances, resources):
    out=output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    source=pathlib.Path(f"configs/maps/{world}.world.json").resolve()
    saved=out/"preview-unchanged.world.json"
    screenshot=out/f"native-{label}-preview.png"
    log=out/"asset-preview.log"
    for path in (saved,screenshot,log):
        assert not path.exists(),path
    with log.open("w",encoding="utf-8") as stream:
        proc=subprocess.Popen([str(editor.resolve()),"--studio-ui","--studio-probe",
            "--map",str(source),"--save-as",str(saved),"--project-root",".",
            "--asset-manifest","configs/assets/nemisis_assets.json"],stdout=stream,stderr=subprocess.STDOUT)
        try:
            def live_window():
                if proc.poll() is not None:
                    raise RuntimeError("Editor exited before asset test")
                return window("^NovaCore World Editor - Candidate$")
            wid=wait_for(live_window)
            xdo("windowfocus","--sync",wid)
            wait_for(lambda:"NOVACORE_STUDIO_READY " in log.read_text(errors="replace"))
            if instances:
                marker=f"NOVACORE_STUDIO_MAP_MESHES instances={instances} resources={resources}"
                wait_for(lambda:marker in log.read_text(errors="replace").splitlines())
                snapshot(wid,out/(world+".png"))
            press_widget(wid,log,"asset-browser")
            press_widget(wid,log,"asset-search",field=True)
            xdo("type","--delay",70,asset)
            press_widget(wid,log,"asset."+asset)
            press_widget(wid,log,"asset-preview")
            def uploaded():
                # The renderer retains the map resources while showing one preview.
                match=re.search(rf"^NOVACORE_STUDIO_ASSET_PREVIEW asset={re.escape(asset)} resident={resources+1} vertices=(\d+) indices=(\d+)$",
                                log.read_text(errors="replace"),re.M)
                return match and int(match.group(1))>0 and int(match.group(2))>0
            wait_for(uploaded)
            snapshot(wid,screenshot)
            press_widget(wid,log,"asset-return")
            # Mouse release can precede the frame that leaves asset preview.
            wait_for(lambda: returned_to_map(log))
            shortcut("s","Control_L")
            wait_for(saved.is_file)
            equivalent(read(saved),read(source))
            request_close(wid)
            assert proc.wait(timeout=20)==0
        except Exception:
            print(log.read_text(errors="replace")[-16000:],flush=True)
            raise
        finally:
            if proc.poll() is None:
                proc.terminate()
                try:
                    proc.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    proc.kill()
                    proc.wait(timeout=5)
    evidence=log.read_text(errors="replace")
    assert "Vulkan world mesh draw submission active:" in evidence
    if instances:
        assert "explicit opaque factor fallback" not in evidence, f"{world} requires supported materials"
    assert not re.search(r"Validation Error|ERROR / SPEC|VUID-|X Error of failed request",evidence,re.I)
    print(f"{asset} GLB preview, GPU resource and unchanged map contract passed",flush=True)


if __name__=="__main__":
    main()
