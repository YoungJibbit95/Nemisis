"""Small axonometric plans from map data. Never copy map strings into the SVG."""
import json
import math
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
BUILTINS = {"outer-facility": "OuterFacility.cpp", "dev-range": "GreyboxWorld.cpp"}
# Static boxes in the two built-in arenas. Runtime props are intentionally omitted.
BOX = re.compile(r'(?:addPrimitive|box)\(world,\s*"[^"]+",\s*GreyboxPrimitiveKind::\w+,\s*'
                 r'(?:Vec3)?\{([0-9F., -]+)\},\s*(?:Vec3)?\{([0-9F., -]+)\}')
SPAWN = re.compile(r'world\.playerSpawn = (?:Vec3)?\{([0-9F., -]+)\}')
EMPTY = b'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 640 330"/>'


def _layout(entry):
    source = entry.source or ROOT / "game/src/dev" / BUILTINS[entry.id]
    if (source.is_symlink() or not source.resolve().is_relative_to(ROOT)
            or not source.is_file() or source.stat().st_size > 8 * 1024 * 1024):
        raise ValueError("Invalid map source")
    text = source.read_text(encoding="utf-8-sig")
    boxes, markers, spawn = [], [], None
    if entry.id in BUILTINS:
        def values(raw):
            return list(map(float, raw.replace("F", "").split(",")))
        boxes = [values(center) + values(extent) for center, extent in BOX.findall(text)]
        match = SPAWN.search(text)
        if match:
            spawn = values(match[1])
    elif source.suffix == ".map":
        for line in text.splitlines():
            tokens = line.split()
            if tokens[:1] == ["box"]:
                boxes.append(list(map(float, tokens[3:9])))
            elif tokens[:1] == ["spawn"]:
                spawn = list(map(float, tokens[1:4]))
    else:
        for obj in json.loads(text)["objects"]:
            if obj["kind"] == "box":
                boxes.append(obj["position"] + obj["halfExtents"])
            elif obj.get("markerType") == "spawn":
                spawn = obj["position"]
            elif obj["kind"] == "mesh":
                markers.append(obj["position"])
    if not boxes or len(boxes) + len(markers) > 16384:
        raise ValueError("No map geometry")
    for group, length in ((boxes, 6), (markers, 3), ([spawn] if spawn is not None else [], 3)):
        for coords in group:
            if len(coords) != length or not all(math.isfinite(x) and abs(x) < 1e5 for x in coords):
                raise ValueError("Invalid map coordinates")
    return boxes, markers, spawn


def _plan(boxes, markers, spawn):
    # Project onto a common 2:1 grid. Far walls, objects, and near walls are
    # composited in that order. Geometry costs stay bounded on city maps.
    def project(x, y, z):
        return x + z, (x - z) * .48 - 1.65 * y

    def lid(box, top):
        x, y, z, w, h, d = box
        return [project(x + i*w, y + top*h, z + j*d)
                for i, j in [(-1, 1), (1, 1), (1, -1), (-1, -1)]]

    hull = [point for b in boxes for side in (-1, 1) for point in lid(b, side)]
    if spawn is not None:
        hull.append(project(*spawn))
    u, v = zip(*hull)
    scale = min(600 / max(1, max(u)-min(u)), 281 / max(1, max(v)-min(v)))
    dx = 320 - (max(u) + min(u)) * .5 * scale
    dy = 175 - (max(v) + min(v)) * .5 * scale

    def point(pair):
        return f"{dx + pair[0]*scale:.1f},{dy + pair[1]*scale:.1f}"

    out = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 640 330">',
           '<defs><linearGradient id="top" x2="0.8" y2="1">'
           '<stop stop-color="#b5fff4"/><stop offset="1" stop-color="#43bbba"/></linearGradient>'
           '<pattern id="grid" width="32" height="16" patternUnits="userSpaceOnUse">'
           '<path d="M16 0 32 8 16 16 0 8Z" fill="#103045" stroke="#296277" stroke-width=".65"/>'
           '</pattern></defs><g stroke="#75dfdf" stroke-width=".9" stroke-linejoin="round">']

    def face(points, color):
        out.append(f'<path d="M{" ".join(map(point, points))}Z" fill="{color}"/>')

    base = min(y - h for _, y, _, _, h, _ in boxes)
    boxes.sort(key=lambda b: b[3]*b[5]+b[4]*(b[3]+b[5]), reverse=True)
    for b in sorted(boxes[:512], key=lambda b: (b[1]+b[4] > base+.5, b[0]-b[2]+2*b[1])):
        x, y, z, w, h, d = b
        top, bottom = lid(b, 1), lid(b, -1)
        face([bottom[3], top[3], top[2], bottom[2]], "#17566c")
        face([bottom[2], top[2], top[1], bottom[1]], "#247f88")
        face(top, "url(#grid)" if y+h <= base+.5 or w*d*scale*scale > 6000 else "url(#top)")
    out.append('</g><g fill="#a5ffe9" opacity=".64">')
    for p in markers[::max(1, math.ceil(len(markers)/400))]:
        a, b = point(project(*p)).split(",")
        out.append(f'<circle cx="{a}" cy="{b}" r="1.7"/>')
    out.append('</g>')
    if spawn is not None:
        out.append(f'<g transform="translate({point(project(*spawn))})" fill="#ffca73">'
                   '<ellipse rx="23" ry="11" opacity=".25"/><ellipse rx="12" ry="5" '
                   'fill="none" stroke="#ffca73" stroke-width="2"/><path d="M0 0V-22" '
                   'stroke="#ffca73" stroke-width="3"/><circle cy="-23" r="6"/></g>')
    out.append('</svg>')
    return "".join(out).encode("ascii")


def atlas(entry):
    """Render a trusted catalog entry. A broken or unfinished map cannot break the launcher."""
    try:
        return _plan(*_layout(entry))
    except (OSError, KeyError, ValueError, TypeError, RecursionError, AttributeError, OverflowError):
        return EMPTY
