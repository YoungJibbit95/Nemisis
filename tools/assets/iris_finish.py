"""Cook deterministic, higher-detail game art from the three pinned Iris GLBs."""

import argparse
import hashlib
import json
import struct
from pathlib import Path

from cook_project_fps_candidate import Writer, elements, require, values
from iris_finish_geometry import bounds, polish
from iris_finish_hood import refine_hood
from iris_finish_surface import add_finish, texcoords

SOURCE_HASHES = {
    "prop_iris_holographic_sight": "d98e2952191f34e64a13d38040227c937208da2ba73bc20fde0462a6ece5781e",
    "prop_iris_vertical_foregrip": "6ed050a810a6f346f782754f6c07db1c686fb21a628fb8aaf082fc6ea13ed2e0",
    "prop_iris_rifle_suppressor": "a2a8373ea8e660cefe4eb03f4efe88f42fa2977232ff9f89f40e5239215663a2",
}
CHANGES = (
    "Subdivided curved opaque edges, softened normals, and added UVs and procedural PBR textures "
    "for Nemisis. Optical geometry, node transforms, and overall bounds retained."
)


def read_glb(data):
    size = struct.unpack_from("<I", data, 12)[0]
    return json.loads(data[20 : 20 + size]), data[28 + size :]


def floats(writer, rows, kind, is_position=False):
    fmt = "<2f" if kind == "VEC2" else "<3f"
    return writer.accessor(
        {"type": kind, "componentType": 5126},
        [struct.pack(fmt, *row) for row in rows],
        is_position,
    )


def finish_primitive(writer, source, binary, primitive, rounded_hood=False):
    attrs = primitive["attributes"]
    name = source["materials"][primitive["material"]]["name"]
    positions = values(source, binary, attrs["POSITION"])
    normals = values(source, binary, attrs["NORMAL"])
    indices = [i for (i,) in values(source, binary, primitive["indices"])]
    faces = list(zip(indices[::3], indices[1::3], indices[2::3]))
    metrics = {
        "material": name,
        "source_vertices": len(positions),
        "source_triangles": len(faces),
        "bounds_m": bounds(positions),
    }

    out = dict(primitive)
    if name in ("Glass", "Reticle_Red"):
        # Keep the transparent pane and emissive silhouette byte-exact.
        out["attributes"] = {
            key: writer.accessor(
                source["accessors"][i], elements(source, binary, i), key == "POSITION"
            )
            for key, i in attrs.items()
        }
        index = primitive["indices"]
        out["indices"] = writer.accessor(
            source["accessors"][index], elements(source, binary, index)
        )
        metrics.update(curved_edges=0, softened_vertices=0, max_curve_mm=0.0)
    else:
        shape = refine_hood if rounded_hood and name == "Metal_Black" else polish
        positions, normals, faces, detail = shape(positions, normals, faces)
        metrics.update(detail)
        out["attributes"] = {
            "POSITION": floats(writer, positions, "VEC3", True),
            "NORMAL": floats(writer, normals, "VEC3"),
        }
        packed_indices = [struct.pack("<H", index) for face in faces for index in face]
        out["indices"] = writer.accessor(
            {"type": "SCALAR", "componentType": 5123}, packed_indices
        )
    if name != "Glass":
        out["attributes"]["TEXCOORD_0"] = floats(writer, texcoords(positions), "VEC2")
    metrics.update(vertices=len(positions), triangles=len(faces))
    return out, metrics


def finish(path):
    """Return a derivative GLB and auditable metadata without changing its input."""
    path = Path(path)
    original = path.read_bytes()
    sha = hashlib.sha256(original).hexdigest()
    require(SOURCE_HASHES.get(path.stem) == sha, f"Unexpected Iris source: {path.name}")
    source, binary = read_glb(original)
    rounded_hood = path.stem == "prop_iris_holographic_sight"
    writer = Writer(source)
    props = []
    for mesh in writer.doc["meshes"]:
        finished = [
            finish_primitive(writer, source, binary, old, rounded_hood)
            for old in mesh["primitives"]
        ]
        mesh["primitives"] = [primitive for primitive, _ in finished]
        props.extend(stats for _, stats in finished)

    add_finish(writer)
    asset = writer.doc["asset"]
    asset["generator"] = "Nemisis iris_finish.py"
    changes = CHANGES + (
        " Rounded the decorative outer optic hood." if rounded_hood else ""
    )
    asset["extras"]["nemisis_finish"] = {"source_sha256": sha, "changes": changes}
    cooked = writer.glb()
    stats = {
        "source": path.name,
        "source_sha256": sha,
        "source_bytes": len(original),
        "derivative": f"{path.stem}_finish.glb",
        "sha256": hashlib.sha256(cooked).hexdigest(),
        "bytes": len(cooked),
        "changes": changes,
        "credit": asset["extras"]["credit"],
        "texture_tiles": 3,
        "texture_width": 64,
        "primitives": props,
    }
    return cooked, stats


def sidecar(original, stats):
    """Keep author, license, dimensions and source paths attached to the derivative."""
    meta = json.loads(original.with_suffix(".metadata.json").read_bytes())
    require(meta["sha256"] == stats["source_sha256"], "Stale Iris source metadata")
    require(meta["attribution"] == stats["credit"], "Mismatched Iris credit")
    return dict(
        meta,
        export="assets/generated/iris/" + stats["derivative"],
        sha256=stats["sha256"],
        source_sha256=stats["source_sha256"],
        modifications=stats["changes"],
        triangles=sum(p["triangles"] for p in stats["primitives"]),
        generated_by="tools/assets/iris_finish.py",
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-dir", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, required=True)
    args = parser.parse_args()
    require(
        args.source_dir.resolve() != args.output_dir.resolve(),
        "Use a separate Iris finish output directory",
    )
    outputs = [finish(args.source_dir / f"{stem}.glb") for stem in SOURCE_HASHES]
    args.output_dir.mkdir(parents=True, exist_ok=True)
    for binary, stats in outputs:
        model = args.output_dir / stats["derivative"]
        meta = sidecar(args.source_dir / stats["source"], stats)
        model.write_bytes(binary)
        model.with_suffix(".metadata.json").write_bytes(
            (json.dumps(meta, indent=2) + "\n").encode("utf-8")
        )
    (args.output_dir / "iris_finish_report.json").write_text(
        json.dumps({"assets": [stats for _, stats in outputs]}, indent=2) + "\n",
        encoding="utf-8",
    )


if __name__ == "__main__":
    main()
