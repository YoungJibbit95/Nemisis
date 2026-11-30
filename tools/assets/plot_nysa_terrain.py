"""Draw the reserve's metric terrain and building plan from its authored paths and cooked collision."""

import argparse
from pathlib import Path

from PIL import Image, ImageDraw

from plot_lore_duels import ROOT, font
from validate_lore_maps import read_map

import sys

sys.path.insert(0, str(Path(__file__).parent / "lore_maps"))
from nysa_terrain import SHELVES, TRACKS
from surfaces import DECK, GRAVEL, WET_MUD

PAPER, INK, MUTED = "#f1f1e6", "#203a32", "#486451"
GREEN, SAND, ROCK, WATER = "#dbe5d0", "#d8c191", "#646a59", "#8fcac4"
ROAD = {DECK: "#a98662", GRAVEL: "#bfb493", WET_MUD: "#a69b7a"}
ROOMS = ("laboratory", "observation", "nw_sample_lab", "se_utility_lab")


def render(path, output):
    boxes, _, half_x, half_z, _ = read_map(path)
    image = Image.new("RGB", (1780, 1110), PAPER)
    draw = ImageDraw.Draw(image)
    scale = min(1190 / (2 * half_x), 864 / (2 * half_z))
    map_x, map_z = 621, 589

    def p(x, z):
        return map_x + scale * x, map_z - scale * z

    def rect(x0, z0, x1, z1, color, outline=None, width=1):
        draw.rectangle((p(x0, z1), p(x1, z0)), fill=color, outline=outline, width=width)

    def label(at, value, size, color=INK, bold=False, anchor="la"):
        draw.text(at, value, font=font(size, bold), anchor=anchor, fill=color)

    def footprint(box, fill, outline=None):
        rect(box.x - box.dx, box.z - box.dz, box.x + box.dx, box.z + box.dz, fill, outline)

    label((66, 33), "Nysa-3", 57, bold=True)
    label((70, 101), "Gelände und Laborzugänge", 28, MUTED)
    label((1708, 66), f"{2 * half_x:g} × {2 * half_z:g} m", 32, anchor="rm")
    draw.line((68, 145, 1712, 145), fill=INK, width=2)
    rect(-half_x, -half_z, half_x, half_z, GREEN)

    for x in range(-70, 80, 10):
        draw.line((p(x, -half_z), p(x, half_z)), "#cbd8c5")
        if x % 20 == 0:
            label((p(x, -half_z)[0], p(x, -half_z)[1] + 6), str(x), 14, MUTED, anchor="mt")
    for z in range(-60, 70, 10):
        draw.line((p(-half_x, z), p(half_x, z)), "#cbd8c5")
        if z % 20 == 0:
            px, py = p(-half_x, z)
            label((px - 9, py), str(z), 14, MUTED, anchor="rm")

    ramp_palette = ("#beccaa", "#abba98", "#98aa84", "#8a9b73", "#7c8c66", "#6e805d")
    for ridge in SHELVES:
        bands = []
        for k in range(151):
            t = ridge.start + (ridge.end - ridge.start) * k / 150
            center, width, height = ridge.section(t)
            cross = []
            for d in (-width - 0.85, -width, -1.6, 1.6, width, width + 0.85):
                x, _, z = ridge.xyz(t, height, center + d)
                cross.append(p(x, z))
            bands.append((height, cross))
        for (h, a), (_, b) in zip(bands, bands[1:]):
            tint = ramp_palette[min(len(ramp_palette) - 1, int(h))]
            for j, col in enumerate((ROCK, tint, SAND, tint, ROCK)):
                draw.polygon((a[j], a[j + 1], b[j + 1], b[j]), fill=col)
    for _, width, material, route in TRACKS:
        draw.line(
            [p(x, z) for x, z in route], ROAD[material], width=round(width * scale), joint="curve"
        )

    rect(-20, 18.6, 20, 27.4, WATER)
    footprint(boxes["dry_walk"], ROAD[DECK])
    for name in ROOMS:
        footprint(boxes[name + "_roof"], "#f6edd6")
    for box in boxes.values():
        if box.name.startswith(
            ("rim_", "upper_lab_", "north_levee_", "basalt_saddle_", "east_spur_")
        ):
            continue
        if box.kind == "floor" or box.name.endswith("_roof"):
            continue
        if box.y - box.dy > 2.15:
            continue
        if box.name.startswith(("trunk", "field_")):
            px, py = p(box.x, box.z)
            r = 3 + scale * box.dx
            draw.ellipse((px - r, py - r, px + r, py + r), fill="#637c59", outline="#425f47")
        else:
            footprint(box, ROCK if box.name.startswith("retaining_") else "#4d6155")
    for box in boxes.values():
        if box.name.startswith("upper_lab_stair_") or box.name == "upper_lab_landing":
            footprint(box, "#ac8760", "#856b50")
    for name in ROOMS:
        for sign in (-1, 1):
            roof = boxes[name + "_roof"]
            wall = boxes[f"{name}_face{sign}_-1"]
            draw.line((p(roof.x - 1.3, wall.z), p(roof.x + 1.3, wall.z)), "#00796d", width=5)
    rect(-half_x, -half_z, half_x, half_z, None, INK, 2)

    sites = (
        ("A", "Probenlabor", "Zwei Eingänge an der Nordschleife", (-44, 42), (-55, 51)),
        ("B", "Zentrallabor", "Außentreppe zum Oberlabor auf +5,35 m", (0, 0), (-6, 12)),
        ("C", "Beobachtungsstation", "Labor zwischen Galerie und Ostweg", (29, -13), (36, -6)),
        ("D", "Versorgungslabor", "Pumpenraum zwischen zwei Außenwegen", (46, -40), (47, -56)),
        ("E", "Basaltsattel", "74 m langer Höhenweg bis +6,0 m", (-28, -42), (-30, -51)),
        ("F", "Drainagedeich", "62 m langer Höhenweg bis +4,5 m", (3, 40), (4, 51)),
        ("G", "Ostsporn", "50 m langer Höhenweg bis +3,0 m", (63, -1), (69, 9)),
        ("H", "Wrackstelle", "Triebwerk östlich des Wasserstegs", (43, 29), (52, 26)),
    )
    label((1230, 174), "Orte und Höhenwege", 35, bold=True)
    for i, (mark, name, detail, anchor, badge) in enumerate(sites):
        bx, by = p(*badge)
        tone = "#426951" if mark in "EFG" else "#883e28" if mark == "H" else "#2f585a"
        draw.line((p(*anchor), (bx, by)), tone, 2)
        draw.ellipse((bx - 12, by - 12, bx + 12, by + 12), fill=tone, outline=PAPER, width=2)
        label((bx, by - 1), mark, 15, PAPER, True, "mm")
        y = 233 + i * 77
        label((1232, y), mark, 21, tone, True)
        label((1272, y - 3), name, 26, bold=True)
        label((1273, y + 28), detail, 18, MUTED)
    draw.line((1230, 856, 1710, 856), fill="#b4c3b1")
    for i, (fill, text) in enumerate(
        (
            (SAND, "Gehspur auf erhöhter Flanke"),
            (ROCK, "Felskante / trennende Mauer"),
            ("#f6edd6", "Begehbarer Gebäudegrundriss"),
            ("#00796d", "Freier Gebäudeeingang"),
        )
    ):
        y = 878 + i * 30
        draw.rectangle((1233, y + 3, 1257, y + 16), fill=fill, outline=MUTED)
        label((1273, y), text, 18)
    draw.line((68, 1052, 1712, 1052), fill=INK, width=2)
    draw.line((80, 1080, 80 + scale * 10, 1080), fill=INK, width=5)
    label((94 + scale * 10, 1080), "10 m", 18, anchor="lm")
    label(
        (360, 1080), "Raster 10 m   ·   +Z nach oben   ·   +X nach rechts", 18, MUTED, anchor="lm"
    )
    label((1710, 1080), "Höhen relativ zum Laborvorhof", 18, MUTED, anchor="rm")
    image.save(output, optimize=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--map", type=Path, default=ROOT / "assets/maps/prototypes/nysa.map")
    parser.add_argument(
        "--output", type=Path, default=ROOT / "docs/map_concepts/nysa/gelaendeplan.png"
    )
    args = parser.parse_args()
    render(args.map, args.output)
