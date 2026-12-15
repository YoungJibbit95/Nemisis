"""Fit curved strips to the individual grass blades in Poly Haven's five clumps."""

import heapq
import io
import json
from math import cos, dist, sin, tau
from random import Random

import numpy as np
from PIL import Image

# Width/depth of the root bed, height scale, number of clumps, dry fraction.
BEDS = {
    "riva": (2.12, 1.12, 0.47, 87, 0.09),
    "sentiero": (2.94, 0.76, 0.22, 115, 0.32),
    "raduno": (1.39, 1.22, 0.335, 83, 0.17),
}


def curves(raw):
    doc = json.loads(raw["grass_medium_02_1k.gltf"])
    binary = raw[doc["buffers"][0]["uri"]]

    def stream(index, width, dtype):
        accessor = doc["accessors"][index]
        view = doc["bufferViews"][accessor["bufferView"]]
        values = np.frombuffer(
            binary,
            dtype,
            offset=view["byteOffset"],
            count=view["byteLength"] // np.dtype(dtype).itemsize,
        )
        return values.reshape(-1, width)

    result = []
    for mesh in doc["meshes"]:
        (primitive,) = mesh["primitives"]
        points = stream(primitive["attributes"]["POSITION"], 3, "<f4").astype(float)
        faces = stream(primitive["indices"], 3, "<u2")
        # Edge distance from the root orders the stations even for curled-over tips.
        edges = [{} for _ in points]
        for a, b, c in faces:
            for i, j in ((a, b), (b, c), (c, a)):
                edges[i][j] = edges[j][i] = dist(points[i], points[j])
        remaining = set(range(len(points)))
        blades = []
        for start in points[:, 1].argsort(kind="stable"):
            if start not in remaining:
                continue
            queue = [(0, start)]
            stations = []
            while queue:
                s, i = heapq.heappop(queue)
                if i not in remaining:
                    continue
                remaining.remove(i)
                stations.append((s, i))
                for j, d in edges[i].items():
                    if j in remaining:
                        heapq.heappush(queue, (s + d, j))
            if stations[-1][0] < 0.055:
                continue
            s, ids = zip(*stations)
            weights = np.exp(
                -(
                    (
                        (np.array(s) / s[-1] - np.array([0, 0.31, 0.67, 1])[:, None])
                        / 0.091
                    )
                    ** 2
                )
            )
            line = weights @ points[list(ids)] / weights.sum(1, keepdims=True)
            line -= line[0].copy()
            if line[1, 1] > 0.005 and line[-1, 1] > 0.028:
                blades.append(line / np.ptp(points[:, 1]))
        result.append(blades)
    return result


# Strip windows in the 1K scan. Fit both edges row by row to the supplied mask.
SCANS = (
    (29, 88, 269, 962),
    (148, 196, 312, 797),
    (362, 420, 290, 714),
    (677, 720, 256, 898),
    (924, 985, 278, 918),
    (808, 880, 283, 618),
)


def texture(raw, style):
    def read(key):
        with Image.open(io.BytesIO(raw[f"grass_medium_02_{key}_1k.jpg"])) as im:
            return np.array(im.convert("RGB"))

    mask = read("alpha")[..., 0] > 190
    xmaps, ymaps = [], []
    for left, right, top, bottom in SCANS:
        y = np.rint(np.linspace(top, bottom, 512)).astype(int)
        selection = mask[y, left:right]
        if not selection.any(axis=1).all():
            raise ValueError("Missing source blade")
        a = left + selection.argmax(axis=1) + 1
        b = right - 2 - selection[:, ::-1].argmax(axis=1)
        u = np.linspace(0.025, 0.975, 32)
        xmaps.append(np.rint(a[:, None] * (1 - u) + b[:, None] * u).astype(int))
        ymaps.append(y[:, None])

    value = {
        "riva": (0.78, 1.04, 0.84),
        "sentiero": (0.99, 1.0, 0.86),
        "raduno": (0.86, 1.06, 0.87),
    }[style]

    def png(key):
        image = read(key).astype(float)
        tiles = []
        for i in range(16):
            scan = 5 if i >= 13 else i % 5
            sampled = image[ymaps[scan], xmaps[scan]]
            if key == "diff":
                if i < 13:
                    sampled *= np.array(value) * (0.87 + 0.09 * (i // 5))
                else:
                    sampled *= np.array([0.92, 0.96, 0.78]) * (0.78 + (i - 13) * 0.11)
                # Diffuse occlusion at the crown, where several blades overlap.
                sampled *= np.linspace(1.09, 0.52, 512)[:, None, None]
            elif key == "arm":
                sampled[:, :, 2] = 0
            tiles.append(sampled)
        data = np.concatenate(tiles, axis=1)
        if key != "diff":
            data = data.reshape(256, 2, 256, 2, 3).mean(axis=(1, 3))
        buf = io.BytesIO()
        Image.fromarray(np.uint8(np.clip(data + 0.5, 0, 255))).save(buf, "PNG")
        return buf.getvalue()

    return {key + ".png": png(key) for key in ("diff", "arm", "nor_gl")}


def geometry(style, clumps):
    w, d, height, count, dry = BEDS[style]
    rng = Random(450 + list(BEDS).index(style))
    vertices = []
    tiers = [[], [], []]
    # Best of five candidates keeps the tuft centres separated without a grid.
    roots = []
    for i in range(count):

        def spot():
            t = rng.random() * tau
            radius = rng.random() ** 0.5 * (1 + 0.07 * sin(5 * t))
            x, z = 0.5 * w * radius * cos(t), 0.5 * d * radius * sin(t)
            if style == "sentiero":
                z += 0.105 * sin(4 * x)
            return x, z

        root = max(
            (spot() for _ in range(5)),
            key=lambda p: min((dist(p, q) for q in roots), default=1),
        )
        roots.append(root)

    for x, z in roots:
        source = rng.choice(clumps)
        turn = rng.random() * tau
        angle = sin(5 * x + 3 * z)
        lift = 0.78 + 0.12 * angle + 0.11 * sin(9 * z - 2 * x)
        if style == "sentiero":
            lift *= 0.89 - 0.2 * z / d
        for blade in rng.choices(source, k=18):
            a = turn + rng.uniform(-0.45, 0.45)
            scale = height * lift * rng.uniform(0.62, 1.18)
            spread = rng.uniform(1, 1.68) * scale
            points = blade @ np.array(
                [
                    [cos(a) * spread, 0, sin(a) * spread],
                    [0, scale, 0],
                    [-sin(a) * spread, 0, cos(a) * spread],
                ]
            )
            points[:, 0] += 0.09 * scale * np.array([0, 0.15, 0.41, 1])
            points[:, 1] = np.maximum(points[:, 1], 0)
            points += np.array(
                [x + rng.uniform(-0.048, 0.048), 0, z + rng.uniform(-0.048, 0.048)]
            )
            phi = rng.random() * tau
            twist = rng.uniform(-0.76, 0.76)
            width = 0.5 * rng.uniform(0.011, 0.022) * min(1.24, 0.79 + scale)
            scan = rng.randrange(13, 16) if rng.random() < dry else rng.randrange(13)
            start = len(vertices)
            for k, (u, half) in enumerate(((0, 0.76), (0.31, 1), (0.67, 0.68), (1, 0))):
                theta = phi + twist * u
                sn, cs = sin(theta), cos(theta)
                # Upward-biased normals approximate light scattered through the tuft.
                ny = 0.69 + 0.22 * u
                lateral = (1 - ny * ny) ** 0.5
                normal = (-sn * lateral, ny, cs * lateral)
                for side in (-1, 1) if half else (0,):
                    p = points[k] + side * width * half * np.array([cs, 0, sn])
                    vertices.append(
                        [
                            *p,
                            *normal,
                            (scan + 0.5 + side * 0.327) / 16,
                            0.978 - 0.956 * u,
                        ]
                    )
            high = [0, 1, 2, 2, 1, 3, 2, 3, 4, 4, 3, 5, 4, 5, 6]
            medium = [0, 1, 4, 4, 1, 5, 4, 5, 6]
            low = [0, 1, 6]
            # Retain curved outlines on exposed blades and along the perimeter.
            cover = points[:, 1].max() / height + 0.18 * ((x / w) ** 2 + (z / d) ** 2)
            for level, stream in enumerate(
                (
                    high,
                    high if cover > 0.32 else medium,
                    high if cover > 0.34 else medium if cover > 0.20 else low,
                )
            ):
                tiers[level].extend(start + j for j in stream)
    if len(vertices) > 65535:
        raise ValueError("Grass mat exceeds its 16-bit vertex budget")
    return np.array(vertices, dtype="<f4"), [
        np.asarray(t, dtype="<u2").reshape(-1, 3) for t in tiers
    ]
