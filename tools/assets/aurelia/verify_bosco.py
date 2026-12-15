"""Verify the shipped planting forms with the standard library only."""

import hashlib
import json
from pathlib import Path

from verify_arboreto import verify_glb

HERE = Path(__file__).resolve().parent
SCRIPT = "tools/assets/aurelia/bosco.py"


def require(condition, label):
    if not condition:
        raise ValueError(f"Bosco validation failed for {label}")


def verify_bosco(root, rows=None):
    root = Path(root)
    kit = json.loads((HERE / "bosco.json").read_bytes())
    plants = kit["plants"]
    require(
        len(plants)
        == len({p["id"] for p in plants})
        == len({p["cooked_sha256"] for p in plants})
        == 6,
        "plant set",
    )
    require(kit["license"] == "CC0-1.0" and len(kit["scans"]) == 4, "scan set")
    for key, source in kit["scans"].items():
        require(
            source["page"] == f"https://ambientcg.com/view?id={key}"
            and source["url"] == f"https://ambientcg.com/get?file={key}_1K-JPG.zip",
            key,
        )
        require(
            len(source["members"]) == 4
            and all(len(digest) == 64 for digest in source["members"].values()),
            key,
        )
    if rows is None:
        rows = json.loads((root / "configs/assets/nemisis_assets.json").read_bytes())[
            "assets"
        ]
    catalog = {row["id"]: row for row in rows}
    require(len(catalog) == len(rows), "duplicate catalog IDs")
    footprint = 0
    for plant in plants:
        name = plant["id"]
        require(name in catalog, f"{name} missing from catalog")
        row = catalog[name]
        exported = Path("assets/generated/aurelia") / (name + ".glb")
        path = root / exported
        raw = path.read_bytes()
        meta = json.loads(path.with_suffix(".metadata.json").read_bytes())
        require(
            row["kind"] == "mesh"
            and row["streamable"]
            and set(plant["tags"]) <= set(row["tags"]),
            name,
        )
        require(
            meta["id"] == name
            and row["cooked"] == meta["export"] == exported.as_posix(),
            name,
        )
        require(meta["source"] == row["source"] == SCRIPT, name)
        require(len(raw) == row["estimated_bytes"] == meta["bytes"], name)
        require(
            hashlib.sha256(raw).hexdigest() == plant["cooked_sha256"] == meta["sha256"],
            name,
        )
        require(
            meta["runtime_up_axis"] == "Y" and meta["collision"] == "visual_only", name
        )
        require(
            meta["dimensions_m"] == plant["dimensions_m"]
            and meta["seed"] == plant["seed"],
            name,
        )
        require(
            all(
                meta[field] == kit[field]
                for field in ("license", "authors", "license_url")
            ),
            name,
        )
        sources = [kit["scans"][k] for k in plant["materials"]]
        require(
            meta["source_sha256"] == [s["sha256"] for s in sources]
            and meta["external_assets"] == [s["page"] for s in sources],
            name,
        )
        require(
            meta["near_triangles"] <= 25000 and meta["leaves_and_petals"] >= 4000, name
        )
        footprint += verify_glb(
            raw, meta, {**plant, "scale_axis": 1, "span_m": plant["dimensions_m"][1]}
        )
    require(footprint < 16 * 2**20, "texture budget")
    print(
        f"Bosco verified 6 GLBs, 18 index streams and {footprint / 2**20:.2f} MiB RGBA8 full mips"
    )


if __name__ == "__main__":
    verify_bosco(HERE.parents[2])
