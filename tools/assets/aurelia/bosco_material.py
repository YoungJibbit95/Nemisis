"""Pack ambientCG bark and scanned leaf detail into opaque PBR atlases."""

import hashlib
import io
import zipfile

import cv2
import numpy as np
from arboreto_crowns import unit


def scans(botany, kit, source_root, download):
    files = {}
    for info in kit["scans"].values():
        file = info["file"]
        raw = botany.pinned_files(
            {"source_key": ".", "files": {file: info}}, source_root, download
        )[file]
        with zipfile.ZipFile(io.BytesIO(raw)) as archive:
            for name, digest in info["members"].items():
                data = archive.read(name)
                if hashlib.sha256(data).hexdigest() != digest:
                    raise ValueError(f"Unexpected scan channel: {name}")
                image = cv2.imdecode(np.frombuffer(data, "u1"), cv2.IMREAD_COLOR)
                if image.shape not in ((1024, 1024, 3), (512, 1024, 3)):
                    raise ValueError(f"Expected 1K scan: {name}")
                files[name] = image[:, :, ::-1]
    return files


def channels(files, key, species=None):
    def read(channel):
        return files[f"{key}_1K-JPG_{channel}.jpg"]

    color = read("Color")
    normal = read("NormalGL")
    orm = np.zeros_like(color)
    orm[:, :, 0] = read("AmbientOcclusion")[:, :, 0] if key.startswith("Bark") else 255
    orm[:, :, 1] = read("Roughness")[:, :, 0]
    if key.startswith("Leaf"):
        # These two shrubs use the intact left and middle leaves. The
        # shared legacy crop starts halfway inside the middle leaf.
        shrub = key == "LeafSet018" and species in ("oleandro", "ginestra")
        if shrub:
            from bosco_shrubs import scan_coordinates

            coordinates = scan_coordinates(species)

        def crop(img):
            if shrub:
                return cv2.remap(img, *coordinates, interpolation=cv2.INTER_LINEAR)
            if key == "LeafSet018":
                return img[56:443, 478:682]
            return np.rot90(img[449:618, 160:496], -1)

        mask = crop(read("Opacity"))[:, :, 0] > 150
        normal = crop(normal).copy()
        if shrub:
            # Turning the source from tip-first to root-first flips both axes.
            normal[:, :, :2] = 255 - normal[:, :, :2]
        elif key == "LeafSet006":
            normal[:, :, :2] = np.stack(
                (normal[:, :, 1], 255 - normal[:, :, 0]), axis=-1
            )
        # Fill edge gutters with the median foreground. The mesh creates the outline.
        color = crop(color).copy()
        orm = crop(orm).copy()
        color[~mask] = np.median(color[mask], axis=0)
        normal[~mask] = [128, 128, 255]
        orm[~mask] = [255, 199, 0]
    return [color, normal, orm]


def material(plant, files, encoder):
    species = plant["species"]
    shrub = species in ("oleandro", "ginestra")
    bark, leaf = [channels(files, key, species) for key in plant["materials"]]
    colors = np.array(plant["palette_srgb"])
    side = plant["texture_side"]
    result = {}
    sizes = {}
    for i, (name, size) in enumerate(
        [("diffuse.jpg", side), ("normal.jpg", 256), ("orm.jpg", 256)]
    ):
        w = size // 4
        h = size // 8
        tree = cv2.resize(bark[i], (3 * w, size), interpolation=cv2.INTER_AREA).astype(
            float
        )
        tile = cv2.resize(leaf[i], (w, h), interpolation=cv2.INTER_AREA).astype(float)
        strip = np.tile(tile, (8, 1, 1))
        if i == 0:
            # Adjust for the paler poplar bark. Retain the ridge detail in the trunk.
            luminance = tree.mean(axis=2, keepdims=True)
            bark_tint = (
                [159, 153, 129] if plant["species"] == "pioppo" else [92, 72, 48]
            )
            tree = 0.36 * tree + 0.64 * np.array(bark_tint) * (
                luminance / np.mean(luminance)
            )
            y, x = np.mgrid[0:h, 0:w] / np.array([h - 1, w - 1])[:, None, None]
            tone = np.clip(
                (tile.mean(2) / tile.mean() - 1) * 2.1 + 0.60 + 0.50 * y, 0.33, 1.42
            )
            tone += 0.15 * np.exp(-(((x - 0.5) * 35) ** 2))
            for row in range(6 if shrub else 8):
                if row >= 6 and len(colors) > 2:
                    # Veined petals and warm throats share the same atlas gutters.
                    petal = (
                        colors[row - 4]
                        * (0.84 + 0.16 * y + 0.065 * np.sin(56 * x))[..., None]
                    )
                    strip[row * h : (row + 1) * h] = np.where(
                        (y < 0.24)[..., None], [232, 154, 38], petal
                    )
                else:
                    ramp = min(1.0, row / 5)
                    strip[row * h : (row + 1) * h] = tone[..., None] * (
                        (1 - ramp) * colors[0] + ramp * colors[1]
                    )
        if plant["species"] in ("lauro", "biancospino"):
            from bosco_hedge import leaf_detail

            leaf_detail(strip, i, plant["species"])
        elif shrub:
            from bosco_shrubs import shrub_surface

            shrub_surface(tree, strip, i, plant["species"], colors)
        data = np.hstack((tree, strip))
        if i == 1:
            data = (unit(data / 127.5 - 1) + 1) * 127.5
        result[name] = encoder(
            np.ascontiguousarray(np.rint(data[:, :, ::-1]).clip(0, 255).astype("u1"))
        )
        sizes[name] = [size, size]
    doc = {
        "materials": [
            {
                "pbrMetallicRoughness": {
                    "metallicFactor": 0.0,
                    "roughnessFactor": 1.0,
                    "baseColorTexture": {"index": 0},
                    "metallicRoughnessTexture": {"index": 2},
                },
                "normalTexture": {"index": 1, "scale": 0.72},
            }
        ],
        "textures": [{"source": i} for i in range(3)],
        "images": [{"uri": name} for name in result],
    }
    return doc, result, sizes
