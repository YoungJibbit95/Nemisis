"""Rebuild the Fiera textile and produce kit. Existing roof and collision IDs stay intact."""
import argparse
from hashlib import sha256
import json
from pathlib import Path

from approdo import pack
from fiera_geometry import cases, herbs, portal, shade, stall
from verify_giardino import KIT
from world_precision import same_scalar, same_vector

SCRIPT = "tools/assets/aurelia/fiera.py"
PREFIX = "env_aur_fiera_"
COUNTERS = {
    # half width, depth, counter height, post offset/radius, roof base, roof half size, lining
    "grande": (2, .75, 1, 1.8, .08, 3.4, 2.2, 1.4, 0),
    "medio": (1.6, .65, .96, 1.4, .08, 3.1, 1.76, 1.05, 1),
    "piccolo": (1.45, .62, .92, 1.36, .06, 2.68, 1.76, 1.092, 0),
}
PARTS = (*COUNTERS, "casse", "aromi", "porta", "vela")
ROOFS = {"env_aur_canopy_red", "env_aur_canopy_ochre"}


def objects(scene):
    def mesh(key, part, x, z, sx=1, sz=1, yaw=0):
        return dict(id="fiera-"+key, name="Fiera | "+part, kind="mesh", assetId=PREFIX+part,
                    position=[x, 0, z], rotationDegrees=[0, yaw, 0], scale=[sx, 1, sz])
    by_id = {o["id"]: o for o in scene}
    pairs = {}
    for o in scene:
        x, y, z = o["position"]
        if o.get("assetId") in ROOFS:
            part, = [name for name, dims in COUNTERS.items() if same_scalar(dims[5], y)]
            w, d, h, offset, radius, _, rx, rz, _ = COUNTERS[part]
            if not same_vector(o["scale"], [rx/2.2, 1, rz/1.4]) or o["rotationDegrees"] != [0, 0, 0]:
                raise ValueError(f"{o['id']} altered canopy footprint")
            anchor, n = o["id"].split("-")
            def at(k):
                return by_id[f"{anchor}-{int(n)-k:04}"]
            for record, pos, size in (
                (at(3), [x, h/2, z], [w, h/2, d]),
                (at(2), [x-offset, y/2, z], [radius, y/2, radius]),
                (at(1), [x+offset, y/2, z], [radius, y/2, radius]),
            ):
                if (not record.get("blocksMovement") or not same_vector(record["position"], pos)
                        or not same_vector(record["halfExtents"], size)):
                    raise ValueError(f"{o['id']} lacks matching support {record['id']}")
            yield mesh(o["id"], part, x, z, yaw=180 if o["assetId"].endswith("ochre") else 0)
            if part == "grande":
                pairs[x, z] = o["id"]
        elif o["name"] == "Market movable cover":
            if not o["blocksMovement"] or not same_vector(o["halfExtents"], [1.1, .52, .65]):
                raise ValueError("unexpected movable cover")
            yield mesh(o["id"], "casse", x, z)
        elif o["name"] == "Mercato | Herb bed":
            w, h, d = o["halfExtents"]
            if not o["blocksMovement"] or not same_scalar(h, .47):
                raise ValueError("unexpected herb bed")
            yield mesh(o["id"], "aromi", x, z, round(w/2, 4), round(d/.7, 6))
    for (x, z), key in sorted(pairs.items()):
        if (x+10, z) in pairs:
            yield mesh("vela-"+key, "vela", x+5, z)
    # The two entrances to the park. Both spans terminate in the masonry of
    # Serra, between Fornace to the north and the Palazzo dei Fiori to the south.
    yield mesh("fioraio", "porta", -35.75, -6.765, 1, .755)
    yield mesh("osteria", "porta", -40.84, 7.52, 1, .989)


def cook(part, images):
    key = PREFIX+part
    if part in COUNTERS:
        surface = stall(*COUNTERS[part])
    else:
        surface = {"casse": cases, "aromi": herbs, "porta": portal, "vela": shade}[part]()
    pbr = dict(baseColorTexture={"index": 0}, metallicRoughnessTexture={"index": 2})
    material = dict(name="Fiera | Tela e bottega", pbrMetallicRoughness=pbr,
                    doubleSided=True, normalTexture={"index": 1}, occlusionTexture={"index": 2})
    doc = dict(materials=[material], textures=[{"source": i} for i in range(3)],
               images=[dict(mimeType="image/png" if i else "image/jpeg", bufferView=i)
                       for i in range(3)])
    data, dimensions = pack(key, doc, images, [surface])
    counts = [len(indices) for indices in surface.levels]
    meta = dict(id=key, source=SCRIPT, export=(KIT/(key+".glb")).as_posix(), category="environment",
                scale_meters=True, runtime_up_axis="Y", gameplay_forward_axis="+Z", origin="local_ground",
                dimensions_m=dimensions, collision="visual_only", sockets=[], triangles=counts[0],
                index_lod_triangles=counts, lods=[key+f"_lod{i}" for i in range(3)],
                texture_sizes=[[1024, 1024], [256, 256], [256, 256]],
                license="Original Nemisis artwork", external_assets=[], sha256=sha256(data).hexdigest())
    tags = ["environment", "aurelia", "pbr", "object:Market", "category:Architecture/Market"]
    row = dict(id=key, kind="mesh", source=SCRIPT, cooked=meta["export"], streamable=True,
               priority=40, estimated_bytes=len(data), tags=tags)
    return data, meta, row


def export(output):
    from fiera_atlas import atlas
    images = atlas()
    rows = []
    for part in PARTS:
        data, meta, row = cook(part, images)
        file = output/meta["export"]
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_bytes(data)
        file.with_suffix(".metadata.json").write_bytes((json.dumps(meta, indent=2)+"\n").encode())
        print(part, meta["dimensions_m"], meta["index_lod_triangles"], len(data), meta["sha256"])
        rows.append(row)
    (output/"fiera.json").write_bytes((json.dumps(rows, indent=2)+"\n").encode())
    return rows


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-root", type=Path, required=True)
    export(parser.parse_args().output_root)
