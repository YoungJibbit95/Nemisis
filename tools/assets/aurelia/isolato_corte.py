"""Architectural details and face lifetimes for the closed Isolato houses."""

import json
from math import cos, pi, sin, sqrt
from pathlib import Path
import struct
import sys

import numpy as np


class Corte:
    """Facade mixin. Each face has a last visible tier, from 0 to 2."""

    roof = False

    def face(self, points, material, coords=None, until=2):
        super().face(points, material, coords)
        self.tiers.extend([until] * (len(points) - 2))

    def panel(self, profile, front, material, back=None, sides=None):
        # The shell, reveals, balcony slabs and roof profile survive both cuts.
        cap = [(x, y, front) for x, y in profile]
        xs, ys = zip(*profile)
        w, h = max(xs) - min(xs), max(ys) - min(ys)
        if back is None:
            self.face(cap, material)
            return
        base = [(x, y, back) for x, y in profile]
        if self.roof:
            # Eaves, ridges and chimneys. Omit the bottoms embedded in the
            # roof plane or seated flush on another stack. Keep the soffits.
            self.face(cap, material)
            self.face(base[::-1], material)
            for i in range(len(cap)):
                # The overhanging caps have visible undersides. Retain them.
                if i == 1 and (material == "ashlar" or material == "oak") and w < self.length:
                    continue
                if i == 3 and (material == "ashlar" or (material == "oak" and w < 1)):
                    continue
                self.face([base[i - 1], base[i], cap[i], cap[i - 1]], material)
            return

        # The upper leaves are hung on the edges of the stone reveals. Swing
        # only their free edges out into the sun. Keep each leaf planar.
        shutter = material == "slats" and front > 0.1
        if shutter:
            hinge = self.hinge
            swing = (0.13, 0.23, 0.282)[int(abs(min(xs) * 13 + min(ys) * 7)) % 3]
            # Keep leaves next to a corner close to their holdbacks. Seen
            # along the street these define the outline against the sky.
            if self.length / 2 - max(abs(x) for x in xs) < 1.15:
                swing *= 0.34

            def swing_out(points):
                turned = []
                pull = w - sqrt(w * w - swing * swing)
                for x, y, z in points:
                    free = x == (max(xs) if hinge > 0 else min(xs))
                    turned.append((x - hinge * pull, y, z + swing) if free else (x, y, z))
                return turned

            cap, base = swing_out(cap), swing_out(base)
        balcony = front > 0.5
        grille = material == "iron" and w < 0.04 and not balcony
        # Forged lozenges are thin hammered plates on both sides of the rail.
        # Their silhouette survives without an internal block at each weld.
        if balcony and max(ys) - min(ys) < 0.35 and w < 0.16 and material in ("brass", "iron"):
            self.face(cap, material, until=1)
            self.face(base[::-1], material, until=1)
            return
        if material == "iron" and w < 0.04 and h > 0.7:
            # Triangular iron pickets terminate in the masonry or rails.
            x = (min(xs) + max(xs)) / 2
            a, b = (x, min(ys), back), (x, max(ys), back)
            last = 0 if grille else 2
            self.face(cap, material, until=last)
            self.face([cap[3], b, a, cap[0]], material, until=last)
            self.face([a, b, cap[2], cap[1]], material, until=last)
            return
        fine = min(w, h) < 0.079 or material in ("brass", "iron")
        dentil = min(ys) >= self.height - 0.21
        lifetime = 0 if grille or dentil else 1 if fine else 2
        if balcony or shutter:
            lifetime = 2
        self.face(cap, material, until=lifetime)
        # Flush applied mouldings, window bars seated against glazing and
        # closed shutters have no observable rear cap.
        if back > 0 and (shutter or balcony or material in ("brass", "iron", "oak")):
            self.face(base[::-1], sides or material, until=lifetime)
        upright = w <= 0.12 and h > 0.7
        embedded = back == -0.18 or (back <= 0 < front)
        for i in range(len(cap)):
            if material == "brass" and back == -0.138 and i in (1, 3):
                continue  # fanlight segments share their radial edges
            if back == -0.012 and i in (1, 3) and front < 0.145:
                continue  # adjacent voussoir extends beyond this joint
            if upright and i in (1, 3) and embedded:
                continue  # joined to head and sill
            if dentil and i == 3:
                continue  # top buried in the cornice
            # Silhouette and broad returns are never flattened. Millimetre
            # bevels, ironwork and narrow wood edges disappear before fronts.
            last = lifetime if balcony or shutter or front - back > 0.18 else min(1, lifetime)
            if fine and not balcony:
                last = 0
            self.face([base[i - 1], base[i], cap[i], cap[i - 1]], sides or material, until=last)

    def trim(self, x, w, lo, hi, d, material="stone", back=0, sides=None):
        super().trim(x, w, lo, hi, d, "cantina" if material == "vinous" else material, back, sides)

    def corner(self, side):
        # A continuous narrow pilaster supports alternately projecting quoins.
        # One folded return, no buried cube faces at the corner.
        edge = self.length / 2
        top = self.height - 0.08
        x = (edge - 0.249) * side
        outer = (edge + 0.119) * side
        self.face([(x, 0.03, 0.119), (outer, 0.03, 0.119),
                   (outer, top, 0.119), (x, top, 0.119)][::side], "ashlar")
        self.face([(x, 0.03, 0.119), (x, top, 0.119),
                   (x, top, 0), (x, 0.03, 0)][::side], "stone")
        for i, y in enumerate(np.arange(0.03, self.height - 0.56, 0.445)):
            inset = (0.372 if i % 2 else 0.535) - 0.123
            left, right = edge - inset, edge + 0.123
            a, b = left * side, right * side
            p, q = (a, y, 0.123), (b, y, 0.123)
            r, s = (b, y + 0.415, 0.123), (a, y + 0.415, 0.123)
            u, v = (a, y, 0), (a, y + 0.415, 0)
            self.face([p, q, r, s][::side], "stone")
            if not i % 2:
                self.face([p, s, v, u][::side], "stone", until=1)
                self.face([u, (x, y, 0), (x, y, 0.123), p][::side], "stone", until=0)
                self.face([s, (x, y + 0.415, 0.123), (x, y + 0.415, 0), v][::side], "stone", until=0)

    def entrance(self, x):
        # Split oak door, inset lower kick plates, central rebate, dressed
        # jamb blocks and an enamel boss at the foot of the fanlight.
        for sign in (-1, 1):
            self.trim(x + sign * 0.405, 0.72, 0.098, 0.203, -0.151, "iron", -0.18)
            for y in (0.42, 1.324):
                self.trim(x + sign * 0.652, 0.30, y, y + 0.044, -0.142, "iron", -0.18)
            for i in range(5):
                y = 0.17 + i * 0.303
                self.trim(x + sign * 0.916, 0.232, y, y + 0.293, 0.154 + (i % 2) * 0.017,
                          "stone", 0.124, "ashlar")
        self.trim(x, 0.039, 0.079, 1.755, -0.133, "oak", -0.18)
        def point(j, radius):
            return x + radius * cos(pi * j / 8), 1.81 + radius * sin(pi * j / 8)

        for i in range(8):
            self.panel([point(i, 0.637), point(i, 0.679), point(i + 1, 0.679),
                        point(i + 1, 0.637)], -0.107, "brass", -0.138)
        self.trim(x, 0.248, 1.756, 1.898, -0.069, "brass", -0.12)
        self.trim(x, 0.135, 2.612, 2.745, 0.206, "maiolica", 0.19)

    def finish(self, style, centers, doors, story):
        for side in (-1, 1):
            self.corner(side)
        for i in sorted(doors):
            self.entrance(centers[i])
        # A continuous painted attic band, edged in projecting limestone.
        # Each panel has four laid tiles. Match tile scale around the corner.
        y = self.height - story + (0.135 if style == "vino" else 0.221)
        size = 0.346 if style == "vino" else 0.464
        span = self.length - 0.534
        count = round(span / (4 * size))
        for i in range(count):
            self.trim(((i + 0.5) / count - 0.5) * span, span / count, y, y + size,
                      0.036, "fregio", None)
        self.trim(0, span, y - 0.066, y, 0.146, "stone")
        self.trim(0, span, y + size, y + size + 0.074, 0.134, "stone")
        # A projecting hood and two stepped corbels above each street window.
        for i, cx in enumerate(centers):
            if i in doors:
                continue
            self.trim(cx, 1.594, 2.675, 2.756, 0.214, "stone")
            self.trim(cx, 1.442, 2.604, 2.675, 0.136, "ashlar")
            for sign in (-1, 1):
                self.trim(cx + sign * 0.603, 0.151, 2.368, 2.604, 0.145, "stone", 0.064)
            self.trim(cx, 0.165, 2.46, 2.636, 0.164, "maiolica", 0.108)


def add_levels(data, tiers):
    """Select whole faces from the final tangent-split near index stream."""
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
    from static_prop_lods import encode

    length = struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20:20 + length])
    binary = bytearray(data[28 + length:])
    primitive, = doc["meshes"][0]["primitives"]
    near = doc["accessors"][primitive["indices"]]
    if near["componentType"] != 5123 or near["count"] != 3 * len(tiers):
        raise ValueError("Isolato triangle order changed during tangent generation")
    source = doc["bufferViews"][near["bufferView"]]
    tris = np.frombuffer(bytes(binary), "<u2", near["count"], source["byteOffset"]).reshape(-1, 3)
    levels = []
    counts = [len(tris)]
    for level in (1, 2):
        indices = tris[tiers >= level]
        counts.append(len(indices))
        binary.extend(bytes(-len(binary) % 4))
        levels.append(len(doc["accessors"]))
        doc["accessors"].append({"bufferView": len(doc["bufferViews"]), "componentType": 5123,
                                 "count": indices.size, "type": "SCALAR"})
        doc["bufferViews"].append({"buffer": 0, "byteOffset": len(binary),
                                   "byteLength": indices.nbytes, "target": 34963})
        binary.extend(indices.tobytes())
    primitive["extras"] = {"novacoreIndexLods": levels}
    return encode(doc, binary), counts
