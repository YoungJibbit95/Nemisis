"""Verify the lighter Mint texture variants without image libraries."""

import hashlib
import json
import struct


def verify_garden_canopy(root, catalog, used):
    for src, name in [
        ("undergrowth/env_under_mint_japanese_maple", "env_aur_maple"),
        ("undergrowth/env_under_mint_autumn_birch", "env_aur_birch"),
        ("mint_green/prop_mint_hydrangea", "env_aur_hydrangea"),
    ]:
        a = (root / "assets/generated" / f"{src}.glb").read_bytes()
        b = (root / "assets/generated/aurelia" / f"{name}.glb").read_bytes()

        def read(x):
            n = struct.unpack_from("<I", x, 12)[0]
            d = json.loads(x[20 : 20 + n])
            return d, x[28 + n :]

        da, ba = read(a)
        db, bb = read(b)
        assert (
            da["meshes"] == db["meshes"]
            and da["accessors"] == db["accessors"]
            and da["materials"] == db["materials"]
        )
        imgs = {i["bufferView"] for i in da["images"]}
        for i, v in enumerate(da["bufferViews"]):
            if i not in imgs:
                w = db["bufferViews"][i]
                assert (
                    ba[
                        v.get("byteOffset", 0) : v.get("byteOffset", 0)
                        + v["byteLength"]
                    ]
                    == bb[
                        w.get("byteOffset", 0) : w.get("byteOffset", 0)
                        + w["byteLength"]
                    ]
                )
        m = json.loads(
            (root / "assets/generated/aurelia" / f"{name}.metadata.json").read_bytes()
        )
        assert (
            m["sha256"] == hashlib.sha256(b).hexdigest() and m["license"] == "CC0-1.0"
        )
        assert len(b) == struct.unpack_from("<I", b, 8)[0]
        record = catalog[name]
        assert name in used and record["source"] == m["source"]
        assert (
            m["id"] == name
            and m["export"]
            == record["cooked"]
            == f"assets/generated/aurelia/{name}.glb"
        )
        assert record["estimated_bytes"] == m["bytes"] == len(b)
        assert (
            m["derived_from"] == src + ".glb"
            and m["derived_source_sha256"] == hashlib.sha256(a).hexdigest()
        )
        assert sorted(m["texture_dimensions"].values()) == [
            [512, 512],
            [512, 512],
            [1024, 1024],
        ]
        assert m["license_url"] and m["authors"] and m["external_assets"]
        print(name, "geometry, existing LOD data, materials and digest verified")
