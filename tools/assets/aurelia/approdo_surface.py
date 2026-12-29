"""Offline PBR bake for the fractured banks. Requires Pillow and NumPy only at cook time."""
import io

import numpy as np
from PIL import Image


def shingle(doc, views):
    """Keep the scanned relief and mineral grain, with less moss on the worn trail."""
    payloads = list(views)
    slot = doc["images"][0]["bufferView"]
    rgb = np.asarray(Image.open(io.BytesIO(views[slot])).convert("RGB"), dtype=float)/255.
    linear = rgb**2.2
    value = linear @ [.2126, .7152, .0722]
    dry = value[..., None]**.79 * [1.21, 1.05, .90]
    # Leave dark cleavage and exposed mineral faces distinct from residual lichens.
    finish = np.clip(.17*linear+.83*dry, 0, 1)**(1/2.2)
    stream = io.BytesIO()
    Image.fromarray(np.rint(255*finish).astype("uint8")).save(
        stream, format="JPEG", quality=93, subsampling=0)
    payloads[slot] = stream.getvalue()
    return payloads


def bake(doc, views):
    # The source contains linear GL normals and packed occlusion / roughness / metal.
    # Preserve the measured grain; darken mineral runoff near the water line.
    def exposure(size):
        v, u = (np.arange(size)+.5)[:, None]/size, (np.arange(size)+.5)[None, :]/size
        x = u*2.*np.pi
        tide = .726+.045*np.sin(x*3+.4)+.014*np.cos(11*x+1.4)+.01*np.sin(23*x)
        seam = np.sin(28*v+1.6*np.cos(2*x)+.8*np.sin(4*x))
        return np.clip((v-tide)*7, 0, 1), np.maximum(0, seam)**7

    payloads = list(views)
    for i, image in enumerate(doc["images"]):
        slot = image["bufferView"]
        source = Image.open(io.BytesIO(views[slot]))
        size = (1024, 512, 512)[i]
        chip = np.array(source.resize((size, size), Image.Resampling.LANCZOS), dtype=float)
        wet, seam = exposure(size)
        if i == 0:
            # Work in linear light. There is no authored transparency.
            luminance = (chip/255.)**2.2
            luminance *= 1.-wet[:, :, None]*[.63, .49, .60]
            luminance *= 1.-.24*seam[:, :, None]
            chip = 255.*luminance**(1/2.2)
        elif i == 1:
            normal = chip/127.5-1.
            normal /= np.linalg.norm(normal, axis=-1, keepdims=True)
            chip = (normal+1.)*127.5
        else:
            chip[:, :, 1] = np.maximum(63., chip[:, :, 1]*(1.-.39*wet+.08*seam))
            chip[:, :, 2] = 0.
        stream = io.BytesIO()
        out = Image.fromarray(np.clip(np.rint(chip), 0, 255).astype("uint8"))
        if i == 0:
            out.save(stream, format="JPEG", quality=91, subsampling=0)
            image["mimeType"] = "image/jpeg"
        else:
            out.save(stream, format="PNG")
            image["mimeType"] = "image/png"
        payloads[slot] = stream.getvalue()
    return payloads
