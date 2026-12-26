"""Ship just the launcher, without a game checkout or any user preferences."""
from pathlib import Path
import re
import sys
from zipfile import ZipFile, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
APP = "tools/nemisis_launcher"
FILES = (
    "Nemisis Launcher.cmd", "LocalMatch.cmd", "LICENSE.md",
    "tools/launch_nemisis.py", "tools/launch_local_match.py", "tools/LocalMatch.ps1",
    "tools/local_match.py", "tools/local_match_atlas.py", "tools/local_match_web.py",
    "tools/local_match_desktop/package.json", "tools/local_match_desktop/main.cjs",
    "tools/local_match_web/index.html", "tools/local_match_web/app.js", "tools/local_match_web/style.css",
    *(f"{APP}/{file}" for file in ("index.html", "app.js", "style.css", "main.cjs", "preload.cjs",
                                   "package.json", "installer.cjs", "installer.py", "core.cjs")),
)


def package(target):
    files = set(FILES)
    css = (ROOT / APP / "style.css").read_text(encoding="utf-8")
    for url in re.findall(r"""url\(['"]?([^'")]+)['"]?\)""", css):
        if url.startswith("data:"):
            continue
        file = (ROOT / APP / url).resolve()
        name = file.relative_to(ROOT).as_posix()
        if file.suffix.lower() not in (".png", ".jpg", ".jpeg", ".webp", ".svg", ".woff2"):
            raise ValueError(f"Unexpected launcher asset: {name}")
        files.add(name)
    for name in files:
        if not (ROOT / name).is_file():
            raise ValueError(f"Missing launcher dependency: {name}")
    target.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(target, "w", ZIP_DEFLATED) as out:
        for name in sorted(files):
            out.write(ROOT / name, name)
        out.writestr("Start.txt", "Windows x64, Python 3.10+ and curl are required. Extract this folder before starting.\r\n"
                     "Open Nemisis Launcher.cmd to choose the game drive or select an existing installation.\r\n"
                     "The first launch downloads the verified Electron runtime. Open LocalMatch.cmd to host.\r\n")
    print(target, target.stat().st_size)


if __name__ == "__main__":
    package((Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "build/packages") / "Nemisis-Launcher.zip")
