"""Rebuild the Frontier Yard editor meshes and reusable PBR tiles (metres, Y up)."""

import argparse
from math import cos, sin, pi, tau
from pathlib import Path
from random import Random
import sys

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent / "lore_maps"))
from field_kit import nysa_leaf
from geometry import Mesh, write_mesh
from layouts import ring
from natural_mesh import face, habitat, ridge, tube
from nysa_understory import fern, sapling, tuft
from surfaces import (ALLOY, BARK, COPPER, DECK, END_GRAIN, FRAME, FROND, GROUND, HULL, LEAF,
                      PANEL, SIGNAL, STONE, STRIP, WHITE, WET_MUD, natural_material)


SPEC = dict(slug="frontier", hull=(76, 113, 118), soil=(95, 98, 88),
            paint=(201, 102, 43), light=(133, 216, 206))


def bake_tiles(output):
    """Periodic height fields; RGB base, tangent normal and linear glTF ORM."""
    tiles = {
        "weathered_hull": (HULL, (73, 113, 118), .55, .52),
        "service_deck": (DECK, (97, 102, 98), .68, .59),
        "stratified_shale": (GROUND, (110, 106, 92), .02, .87),
        "ironstone": (STONE, (143, 89, 64), .02, .81),
        "rift_bark": (BARK, (104, 85, 67), .00, .90),
        "heartwood": (END_GRAIN, (160, 117, 78), .00, .84),
        "wax_leaf": (LEAF, (98, 132, 71), .00, .62),
        "forest_floor": (WET_MUD, (97, 91, 72), .00, .84),
    }
    y, x = np.indices((512, 512), dtype=np.float32) / 512
    result = {}
    for seed, (name, (slot, tint, metal, rough)) in enumerate(tiles.items()):
        rng = Random(606 + seed)
        grain = sum(np.sin(tau * (rng.randrange(8, 63) * x + rng.randrange(-51, 52) * y)
                              + rng.random() * tau) for _ in range(10)) / 10
        warp = np.sin(tau * x) * .28 + np.sin(tau * (x + 2 * y)) * .12
        if slot in (GROUND, STONE):
            bands = np.sin(tau * (y * (8 if slot == GROUND else 4) + warp))
            relief = .15 * bands + .26 * grain + .07 * np.sin(tau * (13 * y + x + warp * 2))
        elif slot == BARK:
            relief = 1 - abs(np.sin(tau * (8 * x + .21 * np.sin(tau * y)))) ** .32 + .3 * grain
        elif slot == END_GRAIN:
            radius = np.hypot(np.sin(pi * (x - .5)), np.sin(pi * (y - .5)))
            relief = .32 * np.cos(tau * (9 * radius + .12 * warp)) + .19 * grain
        elif slot == LEAF:
            midrib = np.exp(-abs(x - .5) * 120)
            veins = np.maximum(0, np.cos(tau * (5 * y - 3 * abs(x - .5)))) ** 16
            relief = .55 * midrib + .26 * veins + .17 * grain
        elif slot == DECK:
            ridges = np.cos(tau * (8 * x + 8 * y)) * np.cos(tau * (8 * x - 8 * y))
            relief = .31 * np.maximum(0, ridges) ** 2 + .09 * grain
        else:
            seam = np.minimum(abs(np.sin(pi * 2 * y)), abs(np.sin(pi * (x + .5))))
            relief = -.54 * np.exp(-seam * 45) + .27 * grain
        base = np.asarray(tint) * (1 + relief[..., None] * .53)
        dx = np.roll(relief, 1, 1) - np.roll(relief, -1, 1)
        dy = np.roll(relief, -1, 0) - np.roll(relief, 1, 0)
        normal = np.stack((dx, dy, np.full_like(dx, .60)), axis=2)
        normal /= np.linalg.norm(normal, axis=2, keepdims=True)
        orm = np.stack((np.clip(.95 + relief * .13, 0, 1),
                        np.clip(rough - relief * .14, 0, 1), np.full_like(dx, metal)), axis=2)
        images = [base, (normal + 1) * 127.5, orm * 255]
        # Bake existing project-authored natural surface studies into the new
        # colours. Fine mineral and fibre detail interrupts the larger forms.
        source = {STONE: "khepra", GROUND: "kairon", BARK: "bark",
                  LEAF: "foliage", WET_MUD: "nysa"}.get(slot)
        if source:
            study = natural_material(source, rough, 1.65, repeat=slot != LEAF)
            for i, sample in enumerate(study[:2]):
                detail = np.asarray(sample.resize((512, 512), Image.Resampling.LANCZOS))
                images[i] = images[i] * .30 + detail * .70
            vectors = images[1] / 127.5 - 1
            images[1] = (1 + vectors / np.linalg.norm(vectors, axis=2, keepdims=True)) * 127.5
        maps = []
        for suffix, pixels in zip(("basecolor", "normal", "orm"), images, strict=True):
            path = output / f"{name}_{suffix}.png"
            Image.fromarray(np.uint8(np.clip(pixels, 0, 255))).save(path)
            maps.append((path.read_bytes(), "image/png"))
        result[slot] = maps
    return result


def wind_tree(mesh, rng, dead=False):
    """Bent trunk with a one-sided crown and visible tapered scaffold branches."""
    trunk = [(0, 0, 0), (-.28, 1.8, .14), (.48, 3.75, .28), (1.36, 5.2, .37)]
    tube(mesh, trunk, [.44, .29, .20, .09], 10)
    for i in range(9):
        a = i * 2.4
        start = (.40 + i * .085, 3.5 + i * .16, .27)
        bend = (start[0] + cos(a) * 1.1 + .26, start[1] + .58, start[2] + sin(a))
        end = (bend[0] + .56 + cos(a) * .8, bend[1] + .62, bend[2] + sin(a) * .9)
        tube(mesh, [start, bend, end], [.14, .075, .016], 7)
        for j in range(4):
            b = a + j * 1.77
            tip = (end[0] + .5 + cos(b) * .8, end[1] + rng.uniform(-.13, .52), end[2] + sin(b) * .8)
            tube(mesh, [end, tip], [.045, .008], 5)
            if not dead:
                for k in range(7):
                    t = k / 7
                    p = tuple(u + (v - u) * t for u, v in zip(end, tip))
                    nysa_leaf(mesh, p, b + (1 if k % 2 else -1), rng.uniform(.58, .98),
                              .15, rng.uniform(-.63, -.14), k, FROND if k % 3 == 0 else LEAF, True)


def plants(mesh, form):
    rng = Random(form)
    if form == "fan_tree":
        habitat(mesh, rng, 0, 0, 7.8, 4.2)
    elif form in ("wind_tree", "bare_snag"):
        wind_tree(mesh, rng, dead=form == "bare_snag")
    elif form == "river_sapling":
        sapling(mesh, (0, 0, 0), 2.65, .6, rng)
    elif form == "sword_fern":
        fern(mesh, (0, 0, 0), 1.45, .34)
    elif form == "sedge_bank":
        for i in range(12):
            tuft(mesh, (rng.uniform(-1.35, 1.35), 0, rng.uniform(-.48, .48)),
                 rng.uniform(.32, .78), rng.random() * tau, rng, i)
    elif form == "broadleaf_cluster":
        for j in range(3):
            x, z = cos(j * 2.4) * .63, sin(j * 2.4) * .58
            for i in range(8):
                nysa_leaf(mesh, (x, 0, z), i * 2.4 + j, rng.uniform(.78, 1.38), .23,
                          rng.uniform(.38, 1.08), i, LEAF if i % 3 else FROND, True)
    elif form == "fallen_trunk":
        route = [(-2.2, .34, -.42), (-.6, .39, 0), (1.1, .32, .18), (2.4, .24, .45)]
        rings = tube(mesh, route, [.32, .38, .29, .22], 12)
        for end, (center, rim) in enumerate(zip((route[0], route[-1]), rings)):
            for i in range(len(rim)):
                a, b = (i + 1) % len(rim), i
                if end:
                    a, b = b, a
                uv = [(.5+.47*cos(tau*j/len(rim)), .5+.47*sin(tau*j/len(rim))) for j in (a,b)]
                face(mesh, END_GRAIN, [center, rim[a], rim[b]], [(.5,.5), *uv])
        tube(mesh, [(-.55, .39, 0), (-.12, .88, -.5), (.31, 1.06, -.9)], [.18, .10, .032], 7)


def rock(mesh, form):
    if form == "forest_floor_8m":
        mesh.quad(WET_MUD, (-4,0,-4), (-4,0,4), (4,0,4), (4,0,-4),
                  ((0,0), (0,2), (2,2), (2,0)))
        return
    shapes = {
        "shale_slab": [(0, 0, 2.8, 1.30)],
        "split_boulders": [(-1, .17, 1.45, 2.35), (1.02, -.08, 1.12, 1.85), (1.73, .63, .49, .43)],
        "scree_patch": [(cos(i * 2.4) * (.38 + i * .13), sin(i * 2.4) * (.38 + i * .09),
                         .66 - i * .033, .63 - i * .029) for i in range(13)],
        "ironstone_spire": [(0, 0, 1.58, 4.2), (-.81, .48, .78, 2.2), (.89, -.54, .62, 1.08)],
        "cliff_buttress": [(-2.12, .12, 2.3, 3.06), (0, -.26, 2.68, 4.87), (2.28, .52, 2.08, 4.11)],
    }
    rng = Random(form)
    for x, z, radius, height in shapes[form]:
        ridge(mesh, rng, "khepra" if form == "ironstone_spire" else "kairon",
              x, .30, z, radius, height, STONE)


def bulkhead(mesh, width, height):
    mesh.box(FRAME, 0, height / 2, 0, width, height, .56)
    bays = round(width / 2)
    for i in range(bays):
        x = -width / 2 + (i + .5) * width / bays
        for side in (-1, 1):
            mesh.box(HULL, x, height * .54, side * .30, width / bays - .12, height * .83, .12)
            mesh.box(SIGNAL, x, height * .21, side * .38, width / bays - .25, .085, .043)
            mesh.beam(ALLOY, (x - .68, height * .34, side * .382),
                      (x + .65, height * .78, side * .382), .09, .065)
    mesh.box(PANEL, 0, .13, 0, width, .26, .86)
    mesh.box(WHITE, 0, height - .08, 0, width, .16, .76)


def wreck(mesh, form):
    if form == "deck_tile_4m":
        mesh.box(FRAME, 0, .08, 0, 4, .16, 4)
        for x in (-.99, .99):
            for z in (-.99, .99):
                mesh.box(DECK, x, .168, z, 1.94, .036, 1.94)
        mesh.box(SIGNAL, 0, .177, 0, .032, .018, 3.92)
    elif form == "hull_wall_4m":
        bulkhead(mesh, 4, 3.2)
    elif form == "hull_wall_8m":
        bulkhead(mesh, 8, 4.8)
    elif form == "jersey_barrier":
        bulkhead(mesh, 4, 1.05)
    elif form == "pressure_portal":
        for sign in (-1, 1):
            mesh.box(HULL, sign * 2.4, 1.9, 0, .8, 3.8, 1.22)
            mesh.box(FRAME, sign * 2.4, .21, 0, 1.04, .42, 1.46)
            mesh.box(STRIP, sign * 2.38, 2.49, -.62, .18, 1.04, .06)
        mesh.box(FRAME, 0, 3.64, 0, 5.6, .72, 1.23)
        mesh.box(SIGNAL, 0, 3.66, -.66, 4.28, .22, .10)
    elif form == "broken_wing":
        # Swept laminated skin, torn spar tips and a contrasting leading edge.
        stations = [(-6, .73, -1.6, 1.4), (-2.4, 1.04, -.9, 1.73),
                    (1.5, 2.19, -.22, 1.09), (6.6, 4.05, 1.25, .28)]
        for (x,y,z,w), (X,Y,Z,W) in zip(stations, stations[1:]):
            top = [(x,y,z-w), (x,y,z+w), (X,Y,Z+W), (X,Y,Z-W)]
            bottom = [(a,b-.32,c) for a,b,c in top]
            mesh.quad(HULL, *top)
            mesh.quad(FRAME, *reversed(bottom))
            for i in (0, 1, 2, 3):
                j = (i+1) % 4
                mesh.quad(ALLOY, bottom[i], bottom[j], top[j], top[i])
            mesh.beam(SIGNAL, top[0], top[3], .16, .23)
            mesh.beam(PANEL, top[1], top[3], .12, .09)
        for j in range(3):
            mesh.beam(FRAME, (-5.85,.61,-2.62+j*.72), (-7.15-j*.25,.16+j*.05,-2.72+j*.81), .22, .21)
        mesh.box(FRAME, -4,.32,-1.1, 1.2,.64,2.1)
    elif form == "drive_collar":
        for z, width in ((-1.6,.59), (.05,.72), (1.6,.50)):
            ring(mesh, FRAME, 0, 3.05, z, 3.48, 2.78, .54, width)
        for i in range(18):
            a = tau*i/18
            x, y = 3.46*cos(a), 3.05+2.78*sin(a)
            mesh.beam(HULL, (x,y,-1.68), (x*.92,3.05+(y-3.05)*.92,1.81), .78,.32)
        for s in (-1,1):
            mesh.box(PANEL, s*2.15,.42,0,1.1,.84,3.72)
    elif form == "keel_section":
        for z in (-.77, .77):
            mesh.beam(HULL, (-7,.51,z),(7,1.12,z), .72,.48)
            mesh.beam(FRAME, (-7,2.69,z),(7,3.3,z), .36,.43)
            for i in range(7):
                x=-7+i*2
                mesh.beam(ALLOY, (x,.51+i*.087+2.18*(i%2),z),
                          (x+2,.51+(i+1)*.087+2.18*((i+1)%2),z), .29,.25)
        for i in range(5):
            x=-6.8+i*3.4
            mesh.box(PANEL,x,.28,0,.98,.56,2.43)
    elif form == "heat_exchanger":
        mesh.box(FRAME, 0, .21, 0, 5.6, .42, 2.68)
        for i in range(12):
            x=-2.38+i*.43
            mesh.box(HULL, x, 1.51, 0, .24, 2.37, 2.12)
        for z in (-.77, .77):
            mesh.beam(COPPER, (-2.61,2.48,z), (2.61,2.48,z), .17, .18)


GROUPS = {
    "flora": ("fan_tree", "wind_tree", "bare_snag", "river_sapling", "sword_fern",
              "broadleaf_cluster", "sedge_bank", "fallen_trunk"),
    "rock": ("forest_floor_8m", "shale_slab", "split_boulders", "scree_patch", "ironstone_spire", "cliff_buttress"),
    "salvage": ("deck_tile_4m", "hull_wall_4m", "hull_wall_8m", "jersey_barrier", "pressure_portal",
                "broken_wing", "drive_collar", "keel_section", "heat_exchanger"),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "assets/generated/frontier")
    output = parser.parse_args().output
    textures = output / "textures"
    textures.mkdir(parents=True, exist_ok=True)
    maps = bake_tiles(textures)
    for group, forms in GROUPS.items():
        for form in forms:
            mesh = Mesh()
            {"flora": plants, "rock": rock, "salvage": wreck}[group](mesh, form)
            surfaces = dict(maps)
            if form == "ironstone_spire":
                surfaces[GROUND] = maps[STONE]
            path = output / f"env_frontier_{form}.glb"
            write_mesh(path, mesh, SPEC, surfaces, occlusion_surfaces=set(surfaces))
            print(path.name, sum(len(batch[3]) // 3 for batch in mesh.batches), path.stat().st_size)


if __name__ == "__main__":
    main()
