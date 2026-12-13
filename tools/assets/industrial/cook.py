"""Offline export of the pinned Poly Haven street hardware as standalone GLBs."""
import argparse
import copy
import hashlib
import io
import json
from pathlib import Path
import struct

import numpy as np
from PIL import Image

KIT = "modular_electric_cables"
POLES = "modular_electricity_poles"
TOOLS = "tools/assets/industrial/cook.py"
CABLING = ("cable_double_alt_long", "cable_double_turn_long", "cable_box_4way",
           "cable_plug_covered_2", "cable_switch")


def digest(data):
    return hashlib.sha256(data).hexdigest()


def read_source(spec, root):
    files = {}
    for path, ref in spec["source_files"].items():
        raw = (root / spec["id"] / path).read_bytes()
        if len(raw) != ref["size"] or digest(raw) != ref["sha256"]:
            raise ValueError(f"Unverified source {path}")
        files[path] = raw
    doc = json.loads(files[spec["id"] + "_2k.gltf"])
    if len(doc["buffers"]) != 1 or any("children" in n or "matrix" in n or "scale" in n for n in doc["nodes"]):
        raise ValueError("Expected the pinned flat rigid glTF scene")
    return doc, files


def accessor(doc, binary, index):
    a = doc["accessors"][index]
    v = doc["bufferViews"][a["bufferView"]]
    dtype = np.dtype({5123: "<u2", 5125: "<u4", 5126: "<f4"}[a["componentType"]])
    width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3}[a["type"]]
    stride = v.get("byteStride", width * dtype.itemsize)
    return np.ndarray((a["count"], width), dtype=dtype, buffer=binary,
                      offset=v.get("byteOffset", 0) + a.get("byteOffset", 0),
                      strides=(stride, dtype.itemsize))


def parts(doc, files, nodes):
    binary = files[doc["buffers"][0]["uri"]]
    for node in nodes:
        q = np.array(node.get("rotation", [0, 0, 0, 1]), dtype="f8")
        q /= np.linalg.norm(q)

        def rotated(attribute):
            v = accessor(doc, binary, attribute).astype("f8")
            return v + 2 * np.cross(q[:3], np.cross(q[:3], v) + q[3] * v)

        for primitive in doc["meshes"][node["mesh"]]["primitives"]:
            attrs = primitive["attributes"]
            p = rotated(attrs["POSITION"]) + node.get("translation", [0, 0, 0])
            n = rotated(attrs["NORMAL"])
            uv = accessor(doc, binary, attrs["TEXCOORD_0"])
            faces = accessor(doc, binary, primitive["indices"]).reshape(-1, 3).astype("i4")
            yield primitive["material"], np.hstack((p, n, uv)), faces


def span(doc, files, length):
    """Sweep the scanned kit's six-sided cable section between preset 02 arms."""
    node = next(n for n in doc["nodes"] if n["name"] == "cable_10cm")
    material, seed, faces = next(parts(doc, files, [{"mesh": node["mesh"]}]))
    bottom = seed[:, 1].min()
    u = (seed[:, 1] - bottom) / np.ptp(seed[:, 1])
    # The source attachment tubes end at +/-0.426 m from each mast axis.
    # Slight overlap avoids cracks between the attachment and the span.
    run = length - 0.80
    segments = round(run / 0.20)
    cx = (seed[:, 0].max() + seed[:, 0].min()) * .5
    for x, y, sag in [(-.45, 5.70, .31), (0, 5.70, .35), (.45, 5.70, .29),
                      (-.20, 4.60, .24), (.20, 4.60, .26)]:
        sag *= (length / 10) ** 2
        for segment in range(segments):
            v = seed.copy()
            t = (segment + u) / segments
            v[:, 0] = x + 2 * (seed[:, 0] - cx)
            v[:, 1] = y - 4 * sag * t * (1 - t) - 2 * seed[:, 2]
            v[:, 2] = run * (t - .5)
            v[:, 4] = -seed[:, 5]
            v[:, 5] = seed[:, 4] - v[:, 4] * (4 * sag * (2 * t - 1) / run)
            yield material, v, faces


def merge(pieces):
    by_material = {}
    for material, vertices, faces in pieces:
        by_material.setdefault(material, []).append((vertices, faces))
    for material, group in sorted(by_material.items()):
        offset, indices = 0, []
        for v, f in group:
            indices.append(f + offset)
            offset += len(v)
        vertices = np.vstack([v for v, _ in group])
        faces = np.vstack(indices)
        vertices[:, 3:6] /= np.linalg.norm(vertices[:, 3:6], axis=1, keepdims=True)
        if not np.isfinite(vertices).all() or faces.min() < 0 or faces.max() >= len(vertices):
            raise ValueError("Invalid vertex or index")
        a, b, c = vertices[faces, :3].transpose(1, 0, 2)
        keep = np.linalg.norm(np.cross(b - a, c - a), axis=1) > 1e-12
        used, ids = np.unique(faces[keep].ravel(), return_inverse=True)
        yield material, vertices[used], ids.reshape(-1, 3)


def crop_region(uv):
    # Wall fittings and wires use only a small portion of the 2K atlas.
    # Keep original texels at their authored scale plus a mip guard band.
    start = np.maximum(0, np.floor(uv.min(axis=0) * 2048) - 16).astype(int)
    end = np.minimum(2048, np.ceil(uv.max(axis=0) * 2048) + 16).astype(int)
    if uv.min() < 0 or uv.max() > 1 or np.prod(end - start) >= 1024 * 1024:
        return None
    uv[:] = (uv * 2048 - start) / (end - start)
    return (*start, *end)


def tangent_frame(v, f):
    """Area-weighted UV derivatives projected onto each vertex's normal plane."""
    e1, e2 = (v[f[:, i]] - v[f[:, 0]] for i in (1, 2))
    a, b = e1[:, :3], e2[:, :3]
    det = e1[:, 6] * e2[:, 7] - e1[:, 7] * e2[:, 6]
    area = np.linalg.norm(np.cross(a, b), axis=1)
    weights = np.divide(area, det, out=np.zeros_like(det), where=np.abs(det) > 1e-14)
    vectors = []
    for data in (a * e2[:, 7:8] - b * e1[:, 7:8], b * e1[:, 6:7] - a * e2[:, 6:7]):
        accumulated = np.zeros_like(v[:, :3])
        weighted = data * weights[:, None]
        for indices in f.T:
            np.add.at(accumulated, indices, weighted)
        vectors.append(accumulated)
    tangent, bitangent = vectors
    normal = v[:, 3:6]
    tangent -= normal * np.sum(normal * tangent, axis=1, keepdims=True)
    invalid = np.linalg.norm(tangent, axis=1) < 1e-12
    fallback = np.eye(3)[np.argmin(np.abs(normal[invalid]), axis=1)]
    tangent[invalid] = np.cross(fallback, normal[invalid])
    tangent /= np.linalg.norm(tangent, axis=1, keepdims=True)
    handedness = np.sum(np.cross(normal, tangent) * bitangent, axis=1)
    return np.column_stack((tangent, np.where(handedness < 0, -1.0, 1.0)))


def glb(asset, doc, files, geometry, crop):
    binary = bytearray()
    mesh = dict(name=asset, primitives=[])
    output = dict(asset=dict(version="2.0", generator="Nemisis street hardware cook"), scene=0,
                  scenes=[dict(nodes=[0])], nodes=[dict(name=asset, mesh=0)], meshes=[mesh],
                  samplers=doc["samplers"], textures=[], images=[], materials=[], accessors=[], bufferViews=[])

    def view(data, target=None):
        binary.extend(b"\0" * (-len(binary) % 4))
        item = dict(buffer=0, byteOffset=len(binary), byteLength=len(data))
        if target:
            item["target"] = target
        binary.extend(data)
        output["bufferViews"].append(item)
        return len(output["bufferViews"]) - 1

    def attribute(values, kind, component=5126):
        values = values.astype({5126: "<f4", 5125: "<u4", 5123: "<u2"}[component])
        index = kind == "SCALAR"
        acc = dict(type=kind, count=len(values), componentType=component,
                   bufferView=view(values.tobytes(), 34963 if index else 34962))
        if kind == "VEC3":
            acc.update(min=values.min(axis=0).tolist(), max=values.max(axis=0).tolist())
        output["accessors"].append(acc)
        return len(output["accessors"]) - 1

    sizes = {}
    for source, v, f in geometry:
        material = copy.deepcopy(doc["materials"][source])
        pbr = material["pbrMetallicRoughness"]
        rect = crop_region(v[:, 6:8]) if crop else None
        for binding in (material["normalTexture"], pbr["baseColorTexture"], pbr["metallicRoughnessTexture"]):
            texture = doc["textures"][binding["index"]]
            uri = doc["images"][texture["source"]]["uri"]
            blob = files[uri]
            mime = "image/jpeg"
            with Image.open(io.BytesIO(blob)) as image:
                if image.size != (2048, 2048):
                    raise ValueError(f"Unexpected atlas size for {uri}")
                if rect:
                    cropped = image.crop(rect)
                    encoded = io.BytesIO()
                    cropped.save(encoded, format="PNG", compress_level=6)
                    blob, mime = encoded.getvalue(), "image/png"
                    sizes[uri] = cropped.size
                elif crop:
                    # Most small wall pieces have scattered UV islands across
                    # the whole atlas. Share the same 1K maps across instances.
                    scaled = image.resize((1024, 1024), Image.Resampling.LANCZOS)
                    encoded = io.BytesIO()
                    scaled.save(encoded, format="JPEG", quality=96, subsampling=0)
                    blob = encoded.getvalue()
                    sizes[uri] = scaled.size
                else:
                    sizes[uri] = image.size
            binding["index"] = len(output["textures"])
            output["textures"].append(dict(sampler=0, source=len(output["images"])))
            output["images"].append(dict(bufferView=view(blob), mimeType=mime))
        material["occlusionTexture"] = dict(index=pbr["metallicRoughnessTexture"]["index"])
        attrs = dict(POSITION=attribute(v[:, :3], "VEC3"), NORMAL=attribute(v[:, 3:6], "VEC3"),
                     TANGENT=attribute(tangent_frame(v, f), "VEC4"),
                     TEXCOORD_0=attribute(v[:, 6:8], "VEC2"))
        indices = attribute(f.ravel(), "SCALAR", 5123 if len(v) < 65535 else 5125)
        mesh["primitives"].append(dict(attributes=attrs, indices=indices, material=len(output["materials"])))
        output["materials"].append(material)
    binary.extend(b"\0" * (-len(binary) % 4))
    output["buffers"] = [dict(byteLength=len(binary))]
    header = json.dumps(output, separators=(",", ":"), allow_nan=False).encode()
    header += b" " * (-len(header) % 4)
    blob = struct.pack("<4sIII4s", b"glTF", 2, len(binary) + len(header) + 28, len(header), b"JSON")
    return blob + header + struct.pack("<I4s", len(binary), b"BIN\0") + binary, sizes


def recipes(source, doc):
    nodes = doc["nodes"]
    if source == POLES:
        for i in ("01", "02", "03"):
            chosen = [n for n in nodes if n["name"].startswith(f"preset_{i}_")]
            yield "pole_" + i, chosen, "pole", ["pole", "street", "overhead"], 0
    elif source == KIT:
        for name in CABLING:
            yield name, [n for n in nodes if n["name"] == name], "wall", ["cable", "wall", "fixture"], 0
        for length in (6, 10):
            yield f"span_{length}m", [n for n in nodes if n["name"] == "cable_10cm"], "span", [
                "wire", "street", "overhead", "cable", "pole"], length
    else:
        wall = source == "power_box_01"
        tags = ["barrel", "storage"] if source == "Barrel_02" else ["electrical", "cabinet"]
        yield source.lower(), nodes, "wall" if wall else "ground", tags, 0


def cook(spec, source_root, save):
    doc, files = read_source(spec, source_root)
    for name, nodes, pivot, tags, length in recipes(spec["id"], doc):
        asset = "env_ind_" + name
        pieces = span(doc, files, length) if length else parts(doc, files, nodes)
        geometry = list(merge(pieces))
        positions = np.vstack([v[:, :3] for _, v, _ in geometry])
        lo, hi = positions.min(axis=0), positions.max(axis=0)
        origin = (lo + hi) / 2
        origin[1] = lo[1]
        if pivot == "pole":
            origin = np.array(next(n["translation"] for n in nodes if n["name"].endswith("_pole")))
        elif pivot == "span":
            origin[:] = 0
        elif pivot == "wall":
            origin[2] = lo[2]
        for _, v, _ in geometry:
            v[:, :3] -= origin
        blob, sizes = glb(asset, doc, files, geometry, spec["id"] == KIT)
        if len(blob) >= 40_000_000:
            raise ValueError(f"{asset} exceeds the per-file limit")
        path = Path(f"assets/generated/industrial/{asset}.glb")
        save(path, blob)
        origins = dict(pole="mast base", ground="bottom center", wall="lower back center, front +Z",
                       span="ground midpoint between matching pole_02 instances, along Z")
        info = dict(id=asset, category="environment", source=spec["page"], export=path.as_posix(),
                    generated_by=TOOLS, source_nodes=[n["name"] for n in nodes], scale_meters=True,
                    runtime_up_axis="Y", gameplay_forward_axis="+Z", origin=origins[pivot],
                    dimensions_m=(hi - lo).round(6).tolist(), bounds_m=np.array([lo-origin, hi-origin]).round(6).tolist(),
                    collision="visual_only", sockets=[], lods=[], license=spec["license"], license_url=spec["license_url"],
                    author=spec["author"], external_assets=[spec["page"]], sha256=digest(blob), bytes=len(blob),
                    triangles=sum(len(f) for _, _, f in geometry), material_count=len(geometry), texture_dimensions=sizes)
        if length:
            info["mast_spacing_m"] = length
        save(path.with_suffix(".metadata.json"), encode(info))
        yield dict(id=asset, kind="mesh", source=TOOLS, cooked=path.as_posix(), streamable=True,
                   priority=42, estimated_bytes=len(blob), tags=["environment", "industrial", "polyhaven", "cc0", "pbr", *tags])


def encode(value):
    return (json.dumps(value, indent=2, allow_nan=False) + "\n").encode()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", required=True, type=Path)
    parser.add_argument("--output-root", required=True, type=Path)
    parser.add_argument("--records", required=True, type=Path)
    parser.add_argument("--check", action="store_true", help="Compare the entire recook without writing")
    args = parser.parse_args()

    def emit(path, data):
        if args.check:
            if data != path.read_bytes():
                raise ValueError(f"Cook mismatch: {path}")
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)

    def save(path, data):
        emit(args.output_root / path, data)

    specs = json.loads(Path(__file__).with_name("sources.json").read_bytes())
    records = [record for spec in specs for record in cook(spec, args.source_root, save)]
    emit(args.records, encode(records))
    print(len(records), "industrial assets,", sum(r["estimated_bytes"] for r in records), "bytes")


if __name__ == "__main__":
    main()
