"""Open, branching crowns grafted to the original Mint trunk and roots."""

import cv2
import numpy as np

UP = np.array([0.0, 1.0, 0.0])


def unit(a):
    return a / np.maximum(1e-10, np.linalg.norm(a, axis=-1, keepdims=True))


def palette(key):
    # Four foliage variations, four blossom or fresh growth variations, bark.
    variations = {
        "sughera": [
            [52, 77, 32],
            [77, 97, 46],
            [89, 113, 49],
            [74, 94, 38],
            [103, 120, 56],
            [88, 109, 48],
            [117, 131, 56],
            [101, 126, 56],
            [120, 97, 77],
        ],
        "pino": [
            [44, 69, 39],
            [65, 83, 48],
            [74, 92, 55],
            [64, 91, 54],
            [90, 111, 57],
            [98, 119, 70],
            [89, 109, 51],
            [70, 92, 41],
            [141, 90, 68],
        ],
        "jacaranda": [
            [47, 70, 44],
            [71, 97, 57],
            [89, 108, 58],
            [71, 99, 54],
            [130, 109, 155],
            [154, 131, 178],
            [183, 162, 200],
            [129, 121, 160],
            [67, 59, 50],
        ],
    }
    return np.array(variations[key], dtype=float)


def atlas(image, channel, key):
    # The left 3/4 preserves original bark. Dedicated leaf strip at the right.
    n = len(image)
    right = n * 3 // 4
    image[:, :right] = cv2.resize(image, (right, n), interpolation=cv2.INTER_AREA)
    u, v = np.meshgrid(np.linspace(-1, 1, n - right), np.arange(n) * 9 / n)
    y = v % 1
    variation = palette(key)[np.floor(v).astype(int)]
    bark = v >= 8
    rng = np.random.default_rng(180)
    grain = rng.normal(0, 0.038, y.shape)
    detail = np.cos((y - 0.37 * np.abs(u)) * 47) * 0.067 + 0.105 * np.exp(
        -np.abs(u) * 19
    )
    # Baked compound leaflets: alternating veins, tip highlights and mottled margins.
    vein = np.sin(y * 91 + u * 1.6 - 8 * np.abs(u))
    margin = np.exp(-np.abs(u) * 4)
    value = (
        0.54 + 0.53 * y + detail + grain + 0.12 * vein * (1 - margin) + 0.08 * margin
    )
    value[bark] = (1 + 0.12 * np.sin(u * 48 + np.sin(7 * y)) + grain)[bark]
    if channel == "diffuse.jpg":
        image[:, right:] = (variation[:, :, ::-1] * value[:, :, None]).clip(0, 255)
    elif channel == "normal.jpg":
        image[:, right:] = (
            unit(np.stack((np.ones_like(u), detail * 0.5, u * 0.32), 2)) * 127.5 + 127.5
        )
    else:
        image[:, right:] = [0, 219, 255]
    return image


def crown(v, faces, source):
    key = source["id"].split("_")[-1]
    pine = key == "pino"
    jac = key == "jacaranda"
    rng = np.random.default_rng({"pino": 57, "sughera": 85, "jacaranda": 106}[key])
    span = np.ptp(v[:, :3], axis=0)
    h = span[1]
    r = span[0] * 0.5
    cut = source["graft_fraction"] * h
    angles = np.arange(6) * np.pi / 3 if jac else (np.arange(4) + 0.5) * np.pi / 2
    roots = np.column_stack((np.cos(angles), np.zeros_like(angles), np.sin(angles))) * (
        0.28 if jac else 0.64
    )
    if pine:
        roots = np.array([[-0.055, 0, 0.02]])
    if jac:
        roots = np.vstack((roots, [0, 0, 0]))
    roots[:, 1] = cut
    # Draw the cut ends into the junctions so the graft overlaps the bark.
    faces = faces[v[faces, 1].min(axis=1) < cut]
    used, remap = np.unique(faces, return_inverse=True)
    trunk = v[used].copy()
    ends = trunk[:, 1] >= cut
    tips = trunk[ends, :3]
    closest = np.linalg.norm(tips[:, None, :] - roots, axis=2).argmin(axis=1)
    trunk[ends, :3] = roots[closest] + (tips - roots[closest]) * 0.14
    trunk[:, 6] *= 0.75
    if key == "sughera":
        # Tuck the wide flat nursery disk inside the root flare.
        base = trunk[:, 1] < 0.091
        trunk[base, 0] *= 0.46
        trunk[base, 2] *= 0.46
        trunk[base, 1] *= 0.18
        trunk[~base, 1] -= 0.091 * 0.82
    verts = [trunk]
    tris = [remap.reshape(-1, 3)]
    length = len(trunk)

    def emit(p, n, uv, t):
        nonlocal length
        block = np.concatenate((p, n, uv), axis=-1).reshape(-1, 8)
        verts.append(block)
        tris.append(length + np.asarray(t).reshape(-1, 3))
        length += len(block)

    def twig(start, end, radius, tip, count):
        axis = unit(end - start)
        a = unit(np.cross(axis, [0.6, 0, 0.8]))
        b = np.cross(axis, a)
        angles = np.arange(count) * np.pi * 2 / count
        n = np.cos(angles[:, None]) * a + np.sin(angles[:, None]) * b
        p = np.vstack(
            (
                start + n * radius - axis * radius * 0.55,
                end + n * tip + axis * tip * 0.45,
            )
        )
        tex = np.column_stack((0.872 + 0.099 * np.sin(angles), np.full(count, 0.908)))
        i = np.arange(count)
        j = (i + 1) % count
        emit(
            p,
            np.vstack((n, n)),
            np.vstack((tex, tex + [0, 0.072])),
            np.column_stack((i, j, i + count, j, j + count, i + count)),
        )

    def pad(center, diameter, blossom):
        count = source["leaves_per_spray"]
        # The dark core is only one-third as wide as the outer spray.
        half = diameter * 0.5
        shape = np.array([1.0, 0.52 if pine else 0.78, 1.0]) * half
        hue = rng.integers(0, 4)
        angles = np.arange(7) * (2 * np.pi / 7)
        ring = np.column_stack(
            (np.cos(angles), rng.uniform(-0.22, 0.22, 7), np.sin(angles))
        )
        core = np.vstack((ring, UP, -UP))
        i = np.arange(7)
        j = (i + 1) % 7
        emit(
            center + core * shape * 0.45,
            unit(core + 0.38 * UP),
            np.column_stack(
                (0.875 + 0.09 * core[:, 0], (hue + 0.31 + core[:, 1] * 0.19) / 9)
            ),
            np.column_stack((i, np.full(7, 7), j, j, np.full(7, 8), i)),
        )
        direction = unit(rng.standard_normal((count, 3)))
        start = center + direction * shape * rng.uniform(0.15, 0.239, (count, 1))
        tips = center + direction * shape * rng.uniform(0.64, 1.20, (count, 1))
        across = unit(np.cross(tips - start, rng.standard_normal((count, 3))))
        spread = across * half * rng.uniform(0.076, 0.19, (count, 1))
        middle = (
            start * 0.46
            + tips * 0.54
            + UP * half * rng.uniform(-0.075, 0.085, (count, 1))
        )
        p = np.stack((start, middle + spread, tips, middle - spread), 1)
        n = unit(direction + 0.79 * UP + across * rng.uniform(-0.55, 0.55, (count, 1)))
        n = unit(
            n[:, None, :]
            + across[:, None, :] * np.array([0, 0.26, 0, -0.26])[None, :, None]
        )
        colour = rng.integers(0, 4, count)
        colour += 4 * (rng.random(count) < blossom)
        uv = np.broadcast_to(
            [[0.875, 0.12], [0.777, 0.43], [0.875, 0.87], [0.973, 0.47]], (count, 4, 2)
        ).copy()
        uv[:, :, 1] = (uv[:, :, 1] + colour[:, None]) / 9
        emit(p, n, uv, np.arange(count)[:, None] * 4 + np.array([[0, 1, 2, 0, 2, 3]]))

    # Offset, uneven branch whorls. Narrower, flatter growth for the umbrella pine.
    layers = [
        (10, 0.76, 0.734 if pine else 0.575),
        (6, 0.49, 0.82 if pine else 0.728),
        (3, 0.19, 0.91 if pine else 0.873),
    ]
    for start in roots:
        collar = 0.209 if pine else (0.073 if jac else 0.20)
        twig(
            start - UP * 0.60 * collar,
            start + UP * 0.75 * collar,
            0.76 * collar,
            0.38 * collar,
            8,
        )
    for level, (branches, width, height) in enumerate(layers):
        for i in range(branches):
            angle = (i + rng.uniform(-0.26, 0.26)) * np.pi * 2 / branches + level * 0.65
            radial = np.array([np.cos(angle), 0, np.sin(angle)])
            endpoint = radial * r * width * rng.uniform(0.82, 1.09) + UP * h * (
                height + rng.uniform(-0.043, 0.05)
            )
            start = roots[np.linalg.norm(roots - endpoint, axis=1).argmin()]
            if level == 2 and jac:
                start = roots[-1]
            middle = (
                0.53 * start
                + 0.47 * endpoint
                + UP * (0.036 * h)
                + np.cross(radial, UP) * r * rng.uniform(-0.1, 0.1)
            )
            radius = 0.097 if pine else (0.055 if jac else 0.151)
            # Extend inside the junction, then fork without a straight radial spoke.
            elbow = (
                start * 0.60
                + middle * 0.40
                + np.cross(radial, UP) * r * 0.041 * np.sin(angle * 5.2)
            )
            elbow[1] += r * 0.052 * np.cos(angle * 2.7)
            twig(start, elbow, radius, radius * 0.73, 7)
            twig(elbow, middle, radius * 0.74, radius * 0.54, 7)
            twig(middle, endpoint, radius * 0.56, radius * 0.20, 6)
            base = r * rng.uniform(0.42, 0.55)
            blossom = rng.uniform(0.18, 0.83) if jac else rng.uniform(0.14, 0.41)
            pad(endpoint, base, blossom)
            for k in range(4):
                a = k * np.pi * 0.5 + angle + rng.uniform(-0.54, 0.54)
                secondary = endpoint + base * np.array(
                    [np.cos(a) * 0.47, rng.uniform(-0.32, 0.37), np.sin(a) * 0.47]
                )
                twig(endpoint, secondary, 0.009 * r, 0.004 * r, 4)
                pad(
                    secondary,
                    base * rng.uniform(0.55, 0.93),
                    blossom * rng.uniform(0.42, 1.04),
                )
    vertices = np.vstack(verts)
    p = vertices[:, :3]
    # Keep the trunk axis at the placement pivot when the crown leans.
    for axis in (0, 2):
        shift = (p[:, axis].min() + p[:, axis].max()) * 0.5
        p[:, axis] -= shift * np.clip((p[:, 1] / h - 0.23) / 0.25, 0, 1)
    scale = span / np.ptp(p, axis=0)
    p *= scale
    vertices[:, 3:6] = unit(vertices[:, 3:6] / scale)
    return vertices, np.vstack(tris)


def crown_lods(near, recipe, lod, source):
    """Thin short interior leaves, protecting visible contours from all sides."""
    import zlib

    doc, data = lod.open_glb(near)
    _, (primitive,) = lod.rigid_primitives(doc)
    p = lod.positions_from(doc, data, primitive).astype("f8")
    triangles = lod.indices_from(doc, data, primitive["indices"]).reshape(-1, 3)
    # Every diamond-shaped leaf owns four consecutive vertices, two faces.
    uv = lod.accessor(
        doc, data, primitive["attributes"]["TEXCOORD_0"], 2, {5126: np.dtype("<f4")}
    )
    first = np.flatnonzero(
        (triangles[:, 1] == triangles[:, 0] + 1)
        & (triangles[:, 2] == triangles[:, 0] + 2)
        & (uv[triangles[:, 1], 0] == np.float32(0.777))
    )
    if len(first) != source["sprays"] * source["leaves_per_spray"]:
        raise ValueError("Unexpected leaf layout")
    pairs = first[:, None] + [0, 1]
    bases = triangles[first, 0]
    importance = np.linalg.norm(p[bases] - p[bases + 2], axis=1)
    # Blend length with a fixed seed so small sprays retain their own coverage.
    score = (
        importance / np.mean(importance)
        + np.random.default_rng(42).random(len(first)) * 0.52
    )
    order = np.argsort(score, kind="stable")
    ids = np.zeros(len(triangles), "i4")
    ids[pairs] = (np.arange(len(first)) + 1)[:, None]
    sequence = np.concatenate([pairs[order].ravel(), np.flatnonzero(ids == 0)])
    protected = np.zeros(len(first) + 1, bool)
    for yaw in range(0, 180, 30):
        for pitch in (-24, 0, 24):
            a, b = np.radians([yaw, pitch])
            x, y, z = p.T
            uv = np.column_stack(
                (
                    x * np.cos(a) + z * np.sin(a),
                    y * np.cos(b) + (x * np.sin(a) - z * np.cos(a)) * np.sin(b),
                )
            )
            points = np.rint((uv - uv.min(0)) * 288 / np.ptp(uv[:, 1]) + 2).astype("i4")
            mask = np.zeros(tuple(points.max(0)[::-1] + 3), np.int32)
            for tri, key in zip(
                points[triangles[sequence]], ids[sequence], strict=True
            ):
                cv2.fillConvexPoly(mask, tri, int(key))
            protected[np.unique(mask)] = True
    out = []
    for fraction in source["lod_leaf_fractions"]:
        keep = protected.copy()
        keep[order[-int(fraction * len(first)) :] + 1] = True
        out.append(triangles[keep[ids]].astype("<u2").tobytes())
    payload = lod.RECIPE_HEADER.pack(lod.MAGIC, lod.source_digest(near), 1)
    payload += lod.PRIMITIVE_HEADER.pack(0, 5123, *(len(stream) // 2 for stream in out))
    recipe.write_bytes(zlib.compress(payload + b"".join(out), 9))
