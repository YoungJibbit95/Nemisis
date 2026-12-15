"""Profile the nursery forms for Aurelia before building shared index LODs."""

import cv2
import numpy as np

from arboreto_crowns import atlas, crown


def unit(a):
    return a / np.maximum(np.linalg.norm(a, axis=-1, keepdims=True), 1e-8)


def resize_maps(images, source, encoder):
    """Keep normal vectors normalized. Grade foliage and bark in the color map only."""
    side = source["texture_side"]
    result, dimensions = {}, {}
    key = source["id"].split("_")[-1]
    for name, blob in images.items():
        size = side if name == "diffuse.jpg" else 256
        original = cv2.imdecode(np.frombuffer(blob, "u1"), cv2.IMREAD_COLOR)
        if original.shape != (2048, 2048, 3):
            raise ValueError(f"{key} expected a 2K map")
        img = cv2.resize(original, (size, size), interpolation=cv2.INTER_AREA).astype(
            "f4"
        )
        if name == "normal.jpg":
            img = (unit(img / 127.5 - 1) + 1) * 127.5
        if name == "diffuse.jpg":
            b, g, r = img.transpose(2, 0, 1).copy()
            if key == "sughera":
                # Suppress the bright orange cork harvest strip and chalk-white branches.
                wood = ((r - g + 22) / 24).clip(0, 1)[..., None]
                bark = (r * 0.20 + g * 0.45 + b * 0.35)[..., None] * [0.57, 0.70, 0.87]
                img = bark * wood + img * [0.86, 0.87, 1.05] * (1 - wood)
            elif key == "pino":
                green = ((g - r) / 24).clip(0, 1)[..., None]
                img += green * img * [-0.38, 0.04, 0.32]
            elif key in ("azalea", "bosso"):
                img = img * ([0.91, 1, 0.9] if key == "azalea" else [0.78, 0.81, 1.08])
        if "graft_fraction" in source:
            img = atlas(img, name, key)
        result[name] = encoder(np.rint(img).clip(0, 255).astype("u1"))
        dimensions[name] = [size, size]
    return result, dimensions


def shape_crown(points, key):
    # Smooth, continuous deformations keep UV-split vertices coincident.
    x, y, z = points.T
    result = points.copy()
    if key in ("palma", "azalea"):
        return result
    if key == "bosso":
        # Break up the moulded grid just above the bed, keeping both ends aligned.
        w = ((y - 0.10) / 0.06).clip(0, 1)
        result[:, 2] += w * (
            0.013 * np.sin(29 * x + 6 * y) * np.sin(21 * y - 3 * x)
            + 0.009 * np.sin(41 * y + 9 * x)
        )
        result[:, 1] += w * 0.015 * np.sin(19 * x + 9 * y + 17 * z)
        return result
    raise ValueError(f"Unexpected plant {key}")


def add_leaves(vertices, indices, source):
    """Scatter pointed leaves on the crown, inheriting local UVs and shading."""
    count, start, length = source["leaf_profile"]
    if not count:
        return vertices, indices
    rng = np.random.default_rng(20261215)
    tris = vertices[indices].astype("f8")
    a, b, c = tris[:, :, :3].transpose(1, 0, 2)
    weights = np.linalg.norm(np.cross(b - a, c - a), axis=1)
    weights *= tris[:, :, 1].min(axis=1) > start * vertices[:, 1].max()
    # Do not orient a leaf from a pointed corner with opposed normals.
    weights *= np.linalg.norm(tris[:, :, 3:6].mean(1), axis=1) > 0.72
    faces = tris[rng.choice(len(tris), count, p=weights / weights.sum())]
    bary = rng.dirichlet([1.25] * 3, count)
    root = np.einsum("ni,nij->nj", bary, faces)
    normal = unit(root[:, 3:6])
    across = unit(np.cross(normal, rng.standard_normal(normal.shape)))
    out = unit(normal + 0.85 * np.cross(across, normal) + [0, 0.28, 0])
    size = rng.uniform(0.58, 1.15, (count, 1)) * length
    center = root[:, :3] + out * size * 0.43
    spread = across * size * 0.23
    points = np.stack(
        (
            root[:, :3] - 0.08 * normal * size,
            center + spread,
            root[:, :3] + out * size,
            center - spread,
        ),
        1,
    )
    shading = unit(normal + 0.26 * out)
    # Stay within one UV chart, even on a seam.
    uv = 0.56 * root[:, None, 6:] + 0.44 * faces[:, [0, 1, 2, 1], 6:]
    uv[:, 3] = 0.5 * (faces[:, 0, 6:] + faces[:, 2, 6:])
    leaves = np.concatenate(
        (points, np.broadcast_to(shading[:, None, :], points.shape), uv), 2
    )
    faces = (
        len(vertices)
        + 4 * np.arange(count)[:, None, None]
        + np.array([[0, 1, 2], [0, 2, 3]])
    )
    return np.vstack((vertices, leaves.reshape(-1, 8))), np.vstack(
        (indices, faces.reshape(-1, 3))
    )


def profile(vertices, indices, source, undergrowth):
    key = source["id"].split("_")[-1]
    v = vertices.astype("f8")
    if "frond_offsets_m" in source:
        groups = undergrowth.ids_by_component(vertices[:, :3], indices)
        for offset in source["frond_offsets_m"]:
            group = groups[offset["first_vertex"]]
            v[groups == group, :3] += offset["translation"]
    p = v[:, :3]
    target = np.ptp(p, axis=0)
    p -= (p.min(axis=0) + p.max(axis=0)) * 0.5
    p[:, 1] += target[1] * 0.5
    if "graft_fraction" in source:
        return crown(v, indices, source)
    normalized = p / target[1]
    # Inverse transpose transports the original shading normals through the warp.
    steps = np.eye(3) * 0.00001
    jac = np.stack(
        [
            (shape_crown(normalized + s, key) - shape_crown(normalized - s, key))
            / 0.00002
            for s in steps
        ],
        1,
    )
    if np.linalg.det(jac).min() <= 0:
        raise ValueError(f"{key} crown deformation folded")
    v[:, 3:6] = unit(np.linalg.solve(jac, v[:, 3:6, None])[:, :, 0])
    p[:] = shape_crown(normalized, key) * target[1]
    v, indices = add_leaves(v, indices, source)
    scale = target / np.ptp(v[:, :3], axis=0)
    v[:, :3] *= scale
    v[:, 3:6] = unit(v[:, 3:6] / scale)
    return v, indices
