"""Material-specific coatings, exposed metal and anti-slip deck from original albedo art."""

from PIL import Image, ImageFilter
import numpy as np
from surfaces import ROOT, SIZE


def industrial_maps(kind, base):
    file = ROOT / "assets/source/textures/lore_industrial" / f"{kind}.jpg"
    with Image.open(file) as source:
        raw = (
            np.asarray(
                source.convert("RGB").resize((SIZE, SIZE), Image.Resampling.LANCZOS),
                dtype="float32",
            )
            / 255
        )
    # Match each edge to its periodic neighbour over a narrow overlap.
    for dim in (0, 1):
        a = np.swapaxes(raw, 0, dim)
        n = 20
        for i in range(n):
            mean = (a[i] + a[-1 - i]) * 0.5
            weight = (1 - i / n) ** 2
            a[i] = (1 - weight) * a[i] + weight * mean
            a[-1 - i] = (1 - weight) * a[-1 - i] + weight * mean
    luma = raw @ np.array([0.2126, 0.7152, 0.0722], dtype="float32")
    median = max(float(np.median(luma)), 0.04)
    # Preserve chromatic staining without forcing the original plate colour on every faction.
    normalized = raw / (np.mean(raw, axis=(0, 1)) + 0.001)
    rgb = np.clip(np.power(normalized, 0.90) * np.array(base), 0, 1)
    broad = (
        np.asarray(
            Image.fromarray(np.uint8(luma * 255)).filter(ImageFilter.GaussianBlur(2)),
            dtype="float32",
        )
        / 255
    )
    seam = np.clip((median * 0.81 - broad) * 3.2, 0, 0.60)
    grain = luma - broad
    h = -seam + grain * (0.46 if kind == "service_deck" else 0.22)
    dx = (np.roll(h, 1, 1) - np.roll(h, -1, 1)) * 2.4
    dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * 2.4
    normal = np.stack((dx, dy, np.ones_like(dx)), axis=2)
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    if kind in ("cladding", "enamel"):
        saturation = raw.max(axis=2) - raw.min(axis=2)
        exposed = (
            np.clip((0.19 - saturation) * 5, 0, 1)
            if kind == "enamel"
            else np.clip((seam - 0.12) * 3, 0, 1)
        )
        metal = 0.045 + 0.81 * exposed
        rough = 0.54 + 0.22 * seam - 0.14 * exposed + grain * 0.35
    else:
        metal = np.clip(0.91 - 0.86 * seam, 0, 1)
        rough = (
            0.33
            + 0.42 * seam
            + (0.10 if kind == "service_deck" else 0.02)
            - grain * 0.75
        )
    orm = np.stack((1 - seam * 0.30, np.clip(rough, 0.16, 0.94), metal), axis=2)
    return [
        Image.fromarray(np.uint8(np.clip(channel, 0, 1) * 255))
        for channel in (rgb, normal * 0.5 + 0.5, orm)
    ]
