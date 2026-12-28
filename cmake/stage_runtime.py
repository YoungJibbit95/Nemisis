"""Incremental Windows preview staging. Keep filters aligned with StageRuntimeData.cmake."""

import os
from pathlib import Path
import shutil
import stat
import sys
import tempfile


def entries(folder):
    with os.scandir(folder) as listing:
        for item in listing:
            yield item.name, item.stat(follow_symlinks=False)


def stage(src, dst, exclude=(), jpg_only=False):
    dst.mkdir(parents=True, exist_ok=True)
    # Windows resolves path casing before opening a directory. Check the
    # directory itself even if its spelling differs in the source listing.
    if getattr(dst.lstat(), "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
        raise ValueError(f"Unexpected link in runtime directory: {dst}")
    existing = {os.path.normcase(name): info for name, info in entries(dst)}
    for name, info in entries(src):
        if name.casefold() in exclude:
            continue
        previous = existing.get(os.path.normcase(name))
        for metadata in (info, previous):
            if getattr(metadata, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
                raise ValueError(f"Unexpected link in runtime data: {src / name} or {dst / name}")
        if stat.S_ISDIR(info.st_mode):
            stage(src / name, dst / name, exclude, jpg_only)
        elif not jpg_only or name.lower().endswith(".jpg"):
            if (previous and stat.S_ISREG(previous.st_mode) and
                    info.st_size == previous.st_size and info.st_mtime_ns == previous.st_mtime_ns):
                continue
            # Never leave a partial model behind on an interrupted copy.
            with tempfile.NamedTemporaryFile(dir=dst, delete=False) as handle:
                pending = Path(handle.name)
            try:
                shutil.copy2(src / name, pending)
                pending.replace(dst / name)
            finally:
                pending.unlink(missing_ok=True)


def main(source, output):
    source, output = source.resolve(), output.resolve()
    if source == output or any(output.is_relative_to(source / name) for name in ("configs", "assets")):
        raise ValueError(f"Invalid runtime staging directory: {output}")
    for folder in ("configs", "assets", "assets/source/textures/lore_surfaces",
                   "assets/source/textures/lore_industrial"):
        for root in (source, output):
            if (root / folder).resolve() != root / folder:
                raise ValueError(f"Unexpected link in runtime directory: {root / folder}")
    stage(source / "configs", output / "configs", ("user",))
    stage(source / "assets", output / "assets", ("source", "briefs"))
    for name in ("lore_surfaces", "lore_industrial"):
        folder = Path("assets/source/textures") / name
        stage(source / folder, output / folder, jpg_only=True)


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
