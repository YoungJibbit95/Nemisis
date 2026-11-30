"""Exercise a real shipped project GLB in the Studio asset browser.
The preview must not modify the authored map or game executable.
"""
import argparse
import pathlib
import re
import subprocess
import sys

sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
from editor_native_roundtrip import wait_for, window, xdo, shortcut, read, equivalent, request_close
from studio_native_roundtrip import press_widget, snapshot


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--editor",type=pathlib.Path,required=True)
    parser.add_argument("--output",type=pathlib.Path,required=True)
    args=parser.parse_args()
    out=args.output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    source=pathlib.Path("configs/maps/editor-room.world.json").resolve()
    saved=out/"preview-unchanged.world.json"
    screenshot=out/"native-crate-preview.png"
    log=out/"asset-preview.log"
    for path in (saved,screenshot,log):
        assert not path.exists(),path
    with log.open("w",encoding="utf-8") as stream:
        proc=subprocess.Popen([str(args.editor.resolve()),"--studio-ui","--studio-probe",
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
            press_widget(wid,log,"asset-browser")
            press_widget(wid,log,"asset-search",field=True)
            xdo("type","--delay",70,"map_cover_crate_01")
            press_widget(wid,log,"asset.map_cover_crate_01")
            press_widget(wid,log,"asset-preview")
            def uploaded():
                match=re.search(r"^NOVACORE_STUDIO_ASSET_PREVIEW asset=map_cover_crate_01 resident=1 vertices=(\d+) indices=(\d+)$",
                                log.read_text(errors="replace"),re.M)
                return match and int(match.group(1))>0 and int(match.group(2))>0
            wait_for(uploaded)
            snapshot(wid,screenshot)
            press_widget(wid,log,"asset-return")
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
    assert not re.search(r"Validation Error|ERROR / SPEC|VUID-|X Error of failed request",evidence,re.I)
    print("Real project crate GLB preview, GPU resource and unchanged map contract passed",flush=True)


if __name__=="__main__":
    main()
