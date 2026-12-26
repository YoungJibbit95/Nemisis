"""Prepare the first-person workspace from the same cook used at runtime."""
import argparse
from pathlib import Path
import json
import shutil


def prepare(root, source=None):
    source = source or root / "build/playtest-vulkan/project-fps-candidate"
    folder = root / "build/studio-fpv46"
    catalog = root / "configs/assets/nemisis_assets.json"
    assets = json.loads(catalog.read_text(encoding="utf-8-sig"))
    folder.mkdir(parents=True, exist_ok=True)
    records = {row["id"]: row for row in assets["assets"]}
    for key, name in (("chr_project_male1", "arms_ready"), ("wpn_project_rifle_m4a1", "rifle_ready")):
        row = records[key]
        glb = source / (name + ".glb")
        dest = folder / glb.name
        meta = json.loads(glb.with_suffix(".metadata.json").read_text(encoding="utf-8-sig"))
        if meta["source"] != row["cooked"]:
            raise ValueError(f"Stale ready rig for {key}")
        if not dest.is_file() or (glb.stat().st_size, glb.stat().st_mtime_ns) != (dest.stat().st_size, dest.stat().st_mtime_ns):
            shutil.copy2(glb, dest)
        row.update(source=meta["source"], cooked=dest.relative_to(root).as_posix(), estimated_bytes=dest.stat().st_size)
        if name == "arms_ready":
            row["tags"] = [tag for tag in row["tags"] if tag != "third_person"] + ["studio_fpv", "first_person"]
        meta.update(id=key, export=row["cooked"])
        dest.with_suffix(".metadata.json").write_text(json.dumps(meta, indent=2), encoding="utf-8")
    if (source / "textures").is_dir():
        for image in (source / "textures").glob("*"):
            if image.is_file():
                dest = folder / "textures" / image.name
                if not dest.exists() or dest.stat().st_mtime_ns != image.stat().st_mtime_ns:
                    dest.parent.mkdir(exist_ok=True)
                    shutil.copy2(image, dest)
    # Studio resolves the optional atlas next to the manifest by basename.
    atlas = catalog.with_suffix(".thumbnails")
    if atlas.is_file():
        alias = folder / "assets.thumbnails"
        if not alias.is_file() or alias.read_bytes() != atlas.read_bytes():
            shutil.copy2(atlas, alias)
    encoded = json.dumps(assets, indent=2)
    (folder / "assets.json").write_text(encoded, encoding="utf-8")
    # Also serve installed Studio shortcuts, which use the project catalog.
    shared = root / "build/studio-first-person"
    shared.mkdir(parents=True, exist_ok=True)
    (shared / "assets.json").write_text(encoded, encoding="utf-8")
    if atlas.is_file():
        shutil.copy2(atlas, shared / "assets.thumbnails")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, help="Directory containing the cooked game rig")
    prepare(Path(__file__).resolve().parents[1], parser.parse_args().source)
