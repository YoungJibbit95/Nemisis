"""Second pass for the four-metre Erba mat, after canonical base centering.

Keep the taller CC0 Grass Medium 02 outlines and both shared index LODs.
Grow a low stratum in gaps. All three surface maps are generated here.
"""

import io
import json
import struct
from math import cos, sin, tau
from random import Random

import numpy as np
from PIL import Image


def meadow_maps():
    """Sixteen full-length blade swatches. UVs inset the edges for filtering."""
    rows, cols = np.mgrid[0:512, 0:512]
    tile = cols // 32
    u = ((cols % 32 + .5) / 16 - 1) / .654
    h = np.clip((.978 - (rows + .5) / 512) / .956, 0, 1)
    # A bent, pale midrib with lengthwise vascular strands and worn tips.
    x = u - .07 * np.sin(6 * h + tile * 13)
    rib = np.exp(-75 * x*x)
    fibre = np.sin(20*x + tile + 2*h) + .4*np.sin(34*x - 4*h)
    edge = np.clip((abs(x)-.63)*2.8, 0, 1)
    wear = np.clip((h-.73)*3.2 + .14*np.sin(12*x + tile), 0, 1)
    palette = np.array([
        [79,118,55], [87,124,56], [98,132,62], [104,133,61],
        [106,141,63], [118,147,66], [87,126,69], [101,138,71],
        [126,149,74], [131,152,71], [139,153,75], [115,142,57],
        [146,151,78], [166,150,87], [174,158,104], [156,139,84],
    ])
    tone = (.51 + .56*np.sqrt(h) + .05*np.sin(tile*5 + h*7)
            + .042*fibre + .105*rib - .042*edge)
    flecks = np.maximum(0, np.sin(21*h + tile*7) * np.cos(10*x + tile) - .74)
    rgb = palette[tile] * tone[..., None] + (wear + flecks)[..., None] * [27, 16, 5]
    # Keep grooves broad. The linear G channel never exposes a glossy base.
    rough = 219 + 9*edge + 8*wear + 5*np.sin(tile*2 + h*5) - 7*rib + 2*fibre
    arm = np.stack((255 - 43*(1-h)**3, rough, np.zeros_like(h)), axis=2)
    nx = .13*np.tanh(6*x) + .045*fibre - .09*edge*np.sign(x)
    ny = .04*np.sin(8*h + tile)
    normal = 127.5 * (1 + np.stack((nx, ny, np.sqrt(1-nx*nx-ny*ny)), axis=2))

    def png(image, half):
        if half:
            image = image.reshape(256, 2, 256, 2, 3).mean(axis=(1, 3))
        buf = io.BytesIO()
        Image.fromarray(np.uint8(np.clip(image + .5, 0, 255))).save(buf, "PNG")
        return buf.getvalue()

    return png(rgb, False), png(arm, True), png(normal, True)


def grow(blades, normals, uv):
    rng = Random(37801)
    roots = blades[:, :2].mean(axis=1)[:, ::2].copy()
    heights = blades[:, :, 1].max(axis=1)
    # Lock box extrema to retain the Studio dimensions, pivot and ground plane.
    skirt = np.max(np.abs(blades[:, :, ::2]), axis=(1, 2)) > 1.94
    short = (heights < .113) & ~skirt
    occupied = roots.copy()
    occupied[short] = 9.
    # Place survivors of the coarsest index stream first. Their distribution
    # still covers the mat after decimation of the intervening blades.
    for stride, start in ((4, 0), (4, 2), (2, 1)):
        for i in range(start, len(blades), stride):
            if not short[i]:
                continue
            # Keep the full maximum lean inside the existing boundary.
            candidates = np.array([(rng.uniform(-1.86, 1.86), rng.uniform(-1.86, 1.86)) for _ in range(5)])
            dx = occupied[:, 0] - candidates[:, 0, None]
            dz = occupied[:, 1] - candidates[:, 1, None]
            occupied[i] = candidates[np.argmax((dx*dx + dz*dz).min(axis=1))]

    for i, leaf in enumerate(blades):
        if skirt[i]:
            continue
        x, z = occupied[i]
        # Correlated moisture and lean across several plants, with individual twist.
        patch = .5 + .27*sin(4*x-2*z) + .21*cos(6*z+1.7*x)
        if not short[i]:
            # Preserve long silhouettes while giving the midsection more body.
            for k, factor in ((0, 1.06), (2, 1.13), (4, 1.09)):
                side = (leaf[k+1]-leaf[k]) * (.5*(factor-1))
                leaf[k] -= side
                leaf[k+1] += side
            continue
        height = rng.uniform(.066, .147) * (.79 + .38 * patch)
        length = rng.uniform(.036, .103)
        width = rng.uniform(.0072, .0116) * (1.14 if i % 4 == 0 else 1.)
        phi = rng.uniform(0, tau)
        twist = rng.uniform(-.68, .68)
        tip = rng.uniform(.64, 1.02)
        swatch = rng.randrange(13, 16) if rng.random() < .24-.19*patch else rng.randrange(4) + int(8*(1-patch))
        for k, (t, profile, lift) in enumerate(((0., .86, 0.), (.31, 1., .48), (.67, .69, .86), (1., 0., tip))):
            a = phi + t*twist
            cx = x + t*t * (.012 + length*cos(phi))
            cz = z + t*t * length*sin(phi)
            for j, sign in enumerate((-1, 1) if profile else (0,)):
                index = 2*k + j
                offset = sign * profile * width
                leaf[index] = (cx - offset*sin(a), lift*height, cz + offset*cos(a))
                # Bent tuft normals with a gentle fold across the two edges.
                ny = .72 + .19*t
                horizontal = (1-ny*ny)**.5
                direction = a + sign*.16
                normals[i, index] = (horizontal*cos(direction), ny, horizontal*sin(direction))
                uv[i, index, 0] = (swatch+.5 + sign*.327)/16


def meadow_finish(data, architecture, encode):
    """Refine the cooker output while retaining the original three index streams."""
    size = struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20:20+size])
    (prim,) = doc["meshes"][0]["primitives"]
    if doc["nodes"][0]["name"] != "env_aur_erba_4m" or len(prim["extras"]["novacoreIndexLods"]) != 2:
        raise ValueError("Expected the three-tier four-metre mat")
    views = doc["bufferViews"]
    parts = [data[28+size+v["byteOffset"]:28+size+v["byteOffset"]+v["byteLength"]] for v in views]

    def stream(index, width, dtype="<f4"):
        a = doc["accessors"][index]
        return np.frombuffer(parts[a["bufferView"]], dtype).reshape(a["count"], width)

    attr = prim["attributes"]
    arrays = {key: stream(attr[key], width).copy() for key, width in
              (("POSITION", 3), ("NORMAL", 3), ("TEXCOORD_0", 2))}
    grow(*(a.reshape(-1, 7, a.shape[1]) for a in arrays.values()))
    positions = arrays["POSITION"]
    bounds = doc["accessors"][attr["POSITION"]]
    if positions.min(0).tolist() != bounds["min"] or positions.max(0).tolist() != bounds["max"]:
        raise ValueError("Meadow drifted outside its source bounds")
    indices = stream(prim["indices"], 1, "<u2")
    if not np.array_equal(architecture.tangent_frames(arrays, indices), indices):
        raise ValueError("Changed tangent topology")
    for key, array in arrays.items():
        parts[doc["accessors"][attr[key]]["bufferView"]] = array.astype("<f4").tobytes()
    for texture, payload in zip(doc["textures"], meadow_maps(), strict=True):
        parts[doc["images"][texture["source"]]["bufferView"]] = payload
    doc["materials"][0]["name"] = "Erba - field and thatch"
    binary = bytearray()
    for view, part in zip(views, parts, strict=True):
        binary.extend(bytes(-len(binary) % 4))
        view.update(byteOffset=len(binary), byteLength=len(part))
        binary.extend(part)
    return encode(doc, binary)
