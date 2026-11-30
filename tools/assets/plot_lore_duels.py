"""Render metric duel plans from authored spawns and native map collision (Pillow)."""

import argparse
import json
import math
from functools import lru_cache
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
PAPER, INK, MUTED = "#f8f7f1", "#20342e", "#526a60"
WALL, LOW, GRID = "#47594f", "#bdc7b8", "#d6dcd2"
TEAMS = ("#135f95", "#a43e63")
FLANK, SIGHT = "#67449a", "#04725b"
WARM, COOL = "#dd8e25", "#47a7c8"
EYE = 1.65


@lru_cache(maxsize=None)
def font(size, bold=False):
    name = "Bold" if bold else "Regular"
    return ImageFont.truetype(str(ROOT / f"assets/ui/fonts/SpaceGrotesk-{name}.otf"), size)


def render(slug):
    duel = json.loads((ROOT / f"configs/maps/duel/{slug}.json").read_text(encoding="utf-8"))
    records = [line.split() for line in (ROOT / f"assets/maps/prototypes/{slug}.map").read_text().splitlines()]
    width, _, depth = map(float, next(r for r in records if r[0] == "bounds")[1:4])
    lights = {tuple(map(float, r[1:4])): tuple(map(float, r[5:8])) for r in records if r[0] == "light"}
    canvas = Image.new("RGB", (1820, 1200), PAPER)
    draw = ImageDraw.Draw(canvas)

    def text(x, y, label, size=23, color=INK, bold=False, anchor="la"):
        draw.text((x, y), label, font=font(size, bold), fill=color, anchor=anchor)

    scale = min(1110 / (2 * width), 915 / (2 * depth))

    def project(x, z):
        return (633 + x * scale, 617 - z * scale)

    def point(p):
        return project(p[0], p[2])

    def circle(x, y, radius, fill, outline=None, line_width=1):
        draw.ellipse((x-radius, y-radius, x+radius, y+radius), fill, outline, width=line_width)

    def diamond(x, y, radius, color):
        draw.polygon(((x, y-radius), (x+radius, y), (x, y+radius), (x-radius, y)), fill=color, outline=PAPER)

    def heading_arrow(x, y, yaw, color):
        angle = math.radians(yaw)
        dx, dy = math.sin(angle), -math.cos(angle)
        tip = (x + 34 * dx, y + 34 * dy)
        bx, by = tip[0] - 13 * dx, tip[1] - 13 * dy
        draw.line((x, y, *tip), color, 4)
        draw.polygon((tip, (bx + 5*dy, by - 5*dx), (bx - 5*dy, by + 5*dx)), fill=color)

    text(64, 33, slug.capitalize(), 63, bold=True)
    text(66, 112, "Duellplan  /  1v1 und 2v2", 27, MUTED)
    text(1754, 69, f"{2*width:g} × {2*depth:g} m   /   Draufsicht", 27, MUTED, anchor="ra")
    draw.line((64, 151, 1754, 151), INK, 2)
    left, top = project(-width, depth)
    right, bottom = project(width, -depth)
    draw.rectangle((left, top, right, bottom), "#eff1e9", outline=GRID, width=2)
    for x in range(math.ceil(-width/10)*10, int(width)+1, 10):
        px, _ = project(x, 0)
        draw.line((px, top, px, bottom), GRID, 1)
        text(px, bottom+7, str(x), 17, MUTED, anchor="ma")
    for z in range(math.ceil(-depth/10)*10, int(depth)+1, 10):
        _, py = project(0, z)
        draw.line((left, py, right, py), GRID, 1)
        text(left-9, py, str(z), 17, MUTED, anchor="rm")

    boxes = []
    for r in records:
        if r[0] != "box" or r[-1] != "1":
            continue
        x, y, z, hx, hy, hz = map(float, r[3:9])
        if y + hy <= 0 or y - hy > EYE:
            continue
        boxes.append((y+hy >= EYE, (*project(x-hx, z+hz), *project(x+hx, z-hz))))
    for blocks_eye, rect in sorted(boxes):
        draw.rectangle(rect, fill=WALL if blocks_eye else LOW)

    # Project the actual support of each elevated contest point, with its deck height.
    for flank in duel["flanks"]:
        fx, level, fz = flank["feet"]
        if level <= 0:
            continue
        for r in records:
            if r[0] != "box" or r[2] != "floor" or r[-1] != "1":
                continue
            x, y, z, hx, hy, hz = map(float, r[3:9])
            if abs(y+hy-level) < .001 and abs(fx-x) <= hx and abs(fz-z) <= hz:
                rect = (*project(x-hx, z+hz), *project(x+hx, z-hz))
                draw.rectangle(rect, fill="#d8e4d7", outline=MUTED, width=2)
                text(rect[0]+5, rect[1]+2, f"+{level:g} m", 17, INK, True)

    for segment in duel["sightlines"]:
        a, b = point(segment["from"]), point(segment["to"])
        draw.line((*a, *b), PAPER, 9)
        draw.line((*a, *b), SIGHT, 5)
        for x, y in (a, b):
            circle(x, y, 5, PAPER, SIGHT, 3)

    for cue in duel["light_cues"]:
        x, y = point(cue["light_position"])
        red, _, blue = lights[tuple(cue["light_position"])]
        circle(x, y, 20, None, WARM if red > blue else COOL, 5)

    flank_ids = {f["id"]: i+1 for i, f in enumerate(duel["flanks"])}
    sidebar_x = 1260
    draw.line((1228, 177, 1228, 1085), GRID, 2)
    text(sidebar_x, 184, "Startplätze und Abgänge", 32, bold=True)
    for i, spawn in enumerate(duel["spawns"]):
        team = spawn.get("slot", spawn.get("team", i))
        letter, color = chr(65+team), TEAMS[team]
        y = 249 + 155*i
        text(sidebar_x, y, letter, 29, color, True)
        parts = spawn["label"].split(" · ", 1)
        text(sidebar_x+44, y, parts[0], 24, INK, True)
        if len(parts) == 2:
            subtitle = parts[1]
            size = 19
            while font(size).getlength(subtitle) > 460:
                size -= 1
            text(sidebar_x+44, y+31, subtitle, size, MUTED)
        for field, yaw, primary in (("feet", "yaw_degrees", True), ("wing_feet", "wing_yaw_degrees", False)):
            x, py = point(spawn[field])
            heading_arrow(x, py, spawn[yaw], color)
            circle(x, py, 8, color if primary else PAPER, color, 4)
        for j, gate in enumerate(spawn["exits"]):
            ident = letter + str(j+1)
            x, py = point(gate["feet"])
            draw.rounded_rectangle((x-13, py-9, x+13, py+9), radius=3, fill=color)
            text(x, py-1, ident, 15, "white", True, "mm")
            target = next(f for f in duel["flanks"] if f["id"] == gate["flank"])
            name = target["label"].split(" · ")[0]
            text(sidebar_x+44, y+60+j*28, f"{ident}   →   F{flank_ids[gate['flank']]}   {name}", 20)
    text(sidebar_x, 570, "Gemeinsame Flanken", 30, bold=True)
    for i, flank in enumerate(duel["flanks"]):
        x, y = point(flank["feet"])
        diamond(x, y, 12, FLANK)
        text(x, y-1, str(i+1), 15, "white", True, "mm")
        name = flank["label"].split(" · ")[0]
        text(sidebar_x, 627+i*35, f"F{i+1}    {name}", 23, FLANK)
    text(sidebar_x, 725, "Freie Sicht auf Augenhöhe", 30, bold=True)
    sightline_spacing = min(34, 75 // max(1, len(duel["sightlines"]) - 1))
    for i, segment in enumerate(duel["sightlines"]):
        distance = math.dist(segment["from"], segment["to"])
        label = f"{distance:.1f} m".replace(".", ",") + "   " + segment["label"]
        size = 20
        while font(size).getlength(label) > 495:
            size -= 1
        text(sidebar_x, 782+sightline_spacing*i, label, size, SIGHT)
    text(sidebar_x, 887, "Zeichenschlüssel", 30, bold=True)
    for i, (color, label) in enumerate(((WALL, "Kollision auf 1,65 m"), (LOW, "Bauteil unter Augenhöhe"))):
        y = 951+35*i
        draw.rectangle((sidebar_x, y-7, sidebar_x+22, y+7), fill=color)
        text(sidebar_x+38, y, label, 20, anchor="lm")
    circle(sidebar_x+6, 1022, 6, None, WARM, 3)
    circle(sidebar_x+23, 1022, 6, None, COOL, 3)
    text(sidebar_x+38, 1022, "Leuchten · warm / kühl", 20, anchor="lm")
    circle(sidebar_x+6, 1057, 6, INK)
    circle(sidebar_x+23, 1057, 6, None, INK, 3)
    text(sidebar_x+38, 1057, "Hauptstart / zweiter Start", 20, anchor="lm")
    draw.line((64, 1123, 1754, 1123), INK, 2)
    scale_end = 68+scale*10
    draw.line((68, 1157, scale_end, 1157), INK, 5)
    for x in (68, scale_end):
        draw.line((x, 1150, x, 1164), INK, 3)
    text(scale_end+13, 1157, "10 m", 20, anchor="lm")
    text(380, 1157, "Raster 10 m   ·   +Z ↑   ·   +X →", 21, MUTED, anchor="lm")
    text(1754, 1157, "Pfeile zeigen Blickrichtungen.", 21, MUTED, anchor="rm")
    canvas.save(ROOT / f"docs/map_concepts/{slug}/duellplan.png", optimize=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("maps", nargs="*", default=["helion", "nysa"])
    for name in parser.parse_args().maps:
        render(name)
