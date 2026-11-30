"""Check walking routes in the cooked lore-map collision data and GLB storage ranges."""

import argparse
from collections import deque
from dataclasses import dataclass
import json
import math
from pathlib import Path
import struct
import sys

import numpy as np


ROOT = Path(__file__).resolve().parents[2]
GRID = 0.25
RADIUS = 0.42
HEIGHT = 1.80
STEP = 0.42
EPS = 0.0001
# Interior names are explicit so deleting a building cannot silently remove its test.
CHECKS = {
    "helion": (["customs", "transit"], ["customs_roof"]),
    "kairon": (["survey", "tip_control"], ["shaft_bed", "conveyor_crossing"]),
    "orison": (
        ["prototype_vault", "aegis_works"],
        ["safety_field", "coil", "rear_catwalk", "rescue_landing"],
    ),
    "nysa": (
        ["laboratory", "observation", "nw_sample_lab", "se_utility_lab", "upper_lab"],
        ["gallery", "dry_walk", "north_levee_crest", "basalt_saddle_crest",
         "east_spur_crest", "upper_lab_landing"],
    ),
    "khepra": (["coolant_pumps", "grid_dispatch"], ["gallery", "coolant_floor"]),
    "boreas": (["archive", "heat_exchange"], ["gallery"]),
    "umbra": (["core_control", "relay"], ["gallery"]),
}


@dataclass(frozen=True)
class Box:
    name: str
    x: float
    y: float
    z: float
    dx: float
    dy: float
    dz: float
    kind: str

    @property
    def top(self):
        return round(self.y + self.dy, 4)


def read_map(path):
    boxes = {}
    props = []
    for line in path.read_text().splitlines():
        fields = line.split()
        if not fields:
            continue
        if fields[0] == "spawn":
            spawn = tuple(map(float, fields[1:4]))
        elif fields[0] == "prop":
            props.append(tuple(map(float, fields[1:4])))
        elif fields[0] == "bounds":
            width, _, depth = map(float, fields[1:4])
        elif fields[0] == "box" and fields[-1] == "1":
            box = Box(fields[1], *map(float, fields[3:9]), fields[2])
            boxes[box.name] = box
    return boxes, spawn, width, depth, props


class WalkingGrid:
    """Support and clearance of a standing player sampled at quarter-metre intervals."""

    def __init__(self, boxes, width, depth):
        xs = np.arange(-width, width + GRID / 2, GRID)
        zs = np.arange(-depth, depth + GRID / 2, GRID)
        self.x0, self.z0 = xs[0], zs[0]
        self.nz = len(zs)
        self.nx = len(xs)
        self.columns = [[] for _ in range(len(xs) * len(zs))]
        # Rounded footprint and full standing height conservatively approximate the capsule.
        footprints = []
        for b in boxes.values():
            ix = np.flatnonzero(abs(xs - b.x) <= b.dx + RADIUS)
            iz = np.flatnonzero(abs(zs - b.z) <= b.dz + RADIUS)
            if not len(ix) or not len(iz):
                continue
            xdist = np.maximum(abs(xs[ix] - b.x) - b.dx, 0)
            zdist = np.maximum(abs(zs[iz] - b.z) - b.dz, 0)
            region = np.s_[ix[0] : ix[-1] + 1, iz[0] : iz[-1] + 1]
            footprint = xdist[:, None] ** 2 + zdist**2 < RADIUS**2
            footprints.append((b, region, footprint))
        for y in sorted({b.top for b in boxes.values()}):
            supported = np.zeros((len(xs), len(zs)), dtype=bool)
            blocked = np.zeros_like(supported)
            for b, region, footprint in footprints:
                if b.top == y:
                    supported[region] |= footprint
                elif b.top > y + EPS and b.y - b.dy < y + HEIGHT - EPS:
                    blocked[region] |= footprint
            for index in np.flatnonzero(supported & ~blocked):
                self.columns[index].append(y)

    def point(self, x, y, z):
        ix = round((x - self.x0) / GRID)
        iz = round((z - self.z0) / GRID)
        i = ix * self.nz + iz
        return (
            (i, y)
            if 0 <= ix < self.nx and 0 <= iz < self.nz and y in self.columns[i]
            else None
        )

    def flood(self, start, restrict=None, forbidden=frozenset()):
        if start is None:
            return set()
        visited = {start}
        queue = deque([start])
        while queue:
            i, y = queue.popleft()
            ix, iz = divmod(i, self.nz)
            for j in (
                i - self.nz if ix else -1,
                i + self.nz if ix + 1 < self.nx else -1,
                i - 1 if iz else -1,
                i + 1 if iz + 1 < self.nz else -1,
            ):
                if j < 0 or j in forbidden:
                    continue
                if restrict:
                    x0, x1, z0, z1 = restrict
                    jx, jz = divmod(j, self.nz)
                    if not (
                        x0 <= self.x0 + jx * GRID <= x1
                        and z0 <= self.z0 + jz * GRID <= z1
                    ):
                        continue
                for h in self.columns[j]:
                    node = (j, h)
                    if abs(h - y) <= STEP + EPS and node not in visited:
                        visited.add(node)
                        queue.append(node)
        return visited


def check_nysa_tracks(grid):
    # These wearing courses physically connect the districts. Checking the
    # drawn curves catches attractive-looking paths that stop at a solid wall.
    sys.path.insert(0, str(Path(__file__).parent / "lore_maps"))
    from nysa_terrain import TRACKS

    issues = []
    checked = 0
    for name, _, _, points in TRACKS:
        blocked = None
        for a, b in zip(points, points[1:]):
            dx, dz = b[0] - a[0], b[1] - a[1]
            length = math.hypot(dx, dz)
            count = math.ceil(length / 0.2)
            for k in range(count + 1):
                for offset in (-0.42, 0, 0.42):
                    x = a[0] + dx * k / count - dz * offset / length
                    z = a[1] + dz * k / count + dx * offset / length
                    ix = round((x - grid.x0) / GRID)
                    iz = round((z - grid.z0) / GRID)
                    if (0 <= ix < grid.nx and 0 <= iz < grid.nz
                            and any(0 <= h <= 0.16 + EPS for h in grid.columns[ix * grid.nz + iz])):
                        checked += 1
                    elif blocked is None:
                        blocked = f"{name}: blocked footpath at ({x:.2f}, {z:.2f})"
        if blocked:
            issues.append(blocked)
    print(f"  {len(TRACKS)} surface tracks, {checked} supported standing samples")
    return issues


def validate_occlusion(path, model):
    slug = path.stem.split("_", 2)[1]
    industrial = {"cladding", "frame", "machined-edge", "industrial-enamel", "service-floor", "equipment-data-plate"}
    if slug in {"helion", "orison", "umbra"}:
        industrial.update(("substrate", "bedrock"))
    for material in model["materials"]:
        packed = material["pbrMetallicRoughness"].get("metallicRoughnessTexture")
        occlusion = material.get("occlusionTexture")
        label = f"{path.name}: {material['name']}"
        if packed is None or material["name"] not in industrial:
            if occlusion is not None:
                raise ValueError(f"{label} declares occlusion without an authored AO channel")
            continue
        if occlusion is None or occlusion["index"] != packed["index"]:
            raise ValueError(f"{label} must use its packed ORM texture for occlusion")
        uv = packed.get("texCoord", 0)
        if occlusion.get("texCoord", 0) != uv or occlusion.get("strength", 1) != 1:
            raise ValueError(f"{label} has mismatched occlusion UVs or strength")
        if occlusion.get("extensions", {}) != packed.get("extensions", {}):
            raise ValueError(f"{label} has mismatched ORM texture transforms")


def validate_glb(path):
    data = path.read_bytes()
    magic, version, length, size, kind = struct.unpack_from("<4sIIII", data)
    if (magic, version, length, kind) != (b"glTF", 2, len(data), 0x4E4F534A):
        raise ValueError(f"{path.name}: invalid GLB header")
    model = json.loads(data[20 : 20 + size])
    validate_occlusion(path, model)
    binary_size, kind = struct.unpack_from("<II", data, 20 + size)
    if kind != 0x004E4942 or binary_size + 28 + size != len(data):
        raise ValueError(f"{path.name}: invalid BIN chunk")
    declared = model["buffers"][0]["byteLength"]
    if not 0 <= binary_size - declared <= 3:
        raise ValueError(f"{path.name}: invalid buffer size")
    views = model["bufferViews"]
    for v in views:
        if v["buffer"] != 0 or v.get("byteOffset", 0) + v["byteLength"] > declared:
            raise ValueError(f"{path.name}: bufferView outside buffer")
    components = {5120: 1, 5121: 1, 5122: 2, 5123: 2, 5125: 4, 5126: 4}
    dims = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}
    for accessor in model["accessors"]:
        v = views[accessor["bufferView"]]
        unit = components[accessor["componentType"]]
        packed = unit * dims[accessor["type"]]
        stride = v.get("byteStride", packed)
        start = accessor.get("byteOffset", 0)
        end = start + (accessor["count"] - 1) * stride + packed
        if (
            accessor["count"] < 1
            or stride < packed
            or end > v["byteLength"]
            or (start + v.get("byteOffset", 0)) % unit
        ):
            raise ValueError(f"{path.name}: accessor outside view or misaligned")
    for mesh in model["meshes"]:
        for primitive in mesh["primitives"]:
            occlusion = model["materials"][primitive["material"]].get("occlusionTexture")
            if occlusion and f"TEXCOORD_{occlusion.get('texCoord', 0)}" not in primitive["attributes"]:
                raise ValueError(f"{path.name}: missing UV attribute for occlusion")
            pos = model["accessors"][primitive["attributes"]["POSITION"]]
            indices = model["accessors"][primitive["indices"]]
            iv = views[indices["bufferView"]]
            dtype = {5121: "u1", 5123: "<u2", 5125: "<u4"}[indices["componentType"]]
            offset = 28 + size + iv.get("byteOffset", 0) + indices.get("byteOffset", 0)
            values = np.ndarray(
                (indices["count"],),
                dtype,
                buffer=data,
                offset=offset,
                strides=(iv.get("byteStride", np.dtype(dtype).itemsize),),
            )
            if indices["count"] % 3 or int(values.max()) >= pos["count"]:
                raise ValueError(f"{path.name}: invalid triangle indices")
            if any(
                model["accessors"][index]["count"] != pos["count"]
                for index in primitive["attributes"].values()
            ):
                raise ValueError(f"{path.name}: mismatched vertex attributes")
    return len(model["accessors"])


def validate(key):
    boxes, spawn, width, depth, props = read_map(
        ROOT / f"assets/maps/prototypes/{key}.map"
    )
    grid = WalkingGrid(boxes, width, depth)
    reached = grid.flood(grid.point(*spawn))
    issues = []
    if not reached or not any(
        abs(b.top - spawn[1]) < EPS
        and abs(b.x - spawn[0]) <= b.dx
        and abs(b.z - spawn[2]) <= b.dz
        for b in boxes.values()
    ):
        issues.append(f"unsupported or obstructed spawn {spawn}")
    print(f"{key} | spawn {spawn} | {len(reached)} reachable positions")
    if key == "nysa":
        issues.extend(check_nysa_tracks(grid))
    interiors, landmarks = CHECKS[key]
    # Seal the building midlines to ensure each entrance has its own outside approach.
    sealed = set()
    for name in interiors:
        roof = boxes[name + "_roof"]
        xs = np.arange(roof.x - roof.dx, roof.x + roof.dx + GRID, GRID)
        for x in xs:
            ix = round((x - grid.x0) / GRID)
            iz = round((roof.z - grid.z0) / GRID)
            sealed.add(ix * grid.nz + iz)
    outside = grid.flood(grid.point(*spawn), forbidden=sealed)
    for name in interiors:
        south = boxes[name + "_face-1_-1"]
        north = boxes[name + "_face1_-1"]
        roof = boxes[name + "_roof"]
        y = round(south.y - south.dy, 4)
        a = (roof.x, y, south.z - 1)
        b = (roof.x, y, north.z + 1)
        first, last = grid.point(*a), grid.point(*b)
        # Confining the traversal to the room width prevents an exterior detour.
        inside = grid.flood(
            first,
            (roof.x - roof.dx + 1, roof.x + roof.dx - 1, a[2] - 0.13, b[2] + 0.13),
        )
        through = last in inside and first in outside and last in outside
        print(f"  {name}: {a} -> {b} | {'PASS' if through else 'FAIL'}")
        if not through:
            issues.append(f"{name} door-to-door {a} -> {b}")
    for name in landmarks:
        b = boxes[name]
        # Some large decks have a building at the centre. Check a clear point on the deck.
        candidates = [
            (b.x + fx * b.dx, b.top, b.z + fz * b.dz)
            for fx, fz in [(0, 0), (0.55, 0), (-0.55, 0), (0, 0.55), (0, -0.55)]
        ]
        found = next((p for p in candidates if grid.point(*p) in reached), None)
        print(f"  {name}: {found or candidates[0]} | {'PASS' if found else 'FAIL'}")
        if not found:
            issues.append(f"{name} deck at y={b.top}")
    stairways = {}
    for b in boxes.values():
        if b.kind == "ledge":
            group, separator, number = b.name.rpartition("_")
            if separator and number.isdecimal():
                stairways.setdefault(group, []).append(b)
    for name, steps in stairways.items():
        ordered = sorted(steps, key=lambda box: box.top)
        rise = (
            max(b.top - a.top for a, b in zip(ordered, ordered[1:]))
            if len(ordered) > 1
            else 0
        )
        if rise > STEP + EPS:
            issues.append(f"{name} riser exceeds {STEP} m")
        print(f"  {name}: {len(steps)} treads, {rise:.3f} m maximum rise")
    if not props:
        issues.append("missing instrument instances")
    for i, (x, y, z) in enumerate(props):
        proxy = boxes.get(f"instrument_{i}")
        if (
            proxy is None
            or abs(proxy.x - x) > EPS
            or abs(proxy.z - z) > EPS
            or abs(proxy.y - proxy.dy - y) > EPS
        ):
            issues.append(
                f"instrument {i} missing a matching collision proxy at {(x, y, z)}"
            )
    print(f"  {len(props)} instrument instances checked")
    equipment = {"helion": ("baggage_customs", "baggage_transit", "baggage_transfer"),
                 "nysa": ("intake_lab", "intake_wet_gate", "intake_survey")}
    for name in equipment.get(key, ()):
        item = boxes.get(name)
        if item is None:
            issues.append(f"missing equipment collider: {name}")
            continue
        for other in boxes.values():
            if other is item or other.top <= item.y - item.dy + EPS or other.y - other.dy >= item.top - EPS:
                continue
            if abs(other.x - item.x) < other.dx + item.dx and abs(other.z - item.z) < other.dz + item.dz:
                issues.append(f"{name} overlaps {other.name}")
    map_lines = (ROOT / f"assets/maps/prototypes/{key}.map").read_text().splitlines()
    fixture_count = 0
    placed = {}
    lab_entrances = set()
    for line in map_lines:
        fields = line.split()
        if not fields:
            continue
        if fields[0] == "light":
            values = np.array(fields[1:], dtype=float)
            if (
                len(values) != 8
                or not np.isfinite(values).all()
                or values[3] <= 0
                or values[7] <= 0
                or min(values[4:7]) < 0
                or max(values[4:7]) > 1
            ):
                issues.append(f"invalid light: {line}")
            fixture_count += 1
        if fields[0] == "model":
            kind = fields[1]
            i = placed.get(kind, 0)
            x, y, z = map(float, fields[2:5])
            yaw = float(fields[5]) if len(fields) == 6 else 0.0
            if len(fields) not in (5, 6) or not math.isfinite(yaw):
                issues.append(f"invalid model orientation: {line}")
            if kind == "env_nysa_sample_vault_01" and yaw != 180.0:
                issues.append("sample vault doors must face into the northwest lab")
            if kind == "env_nysa_lab_portal_01":
                side = -1 if yaw == 180 else 1
                prefix = "nw_sample_lab"
                left = boxes.get(f"{prefix}_face{side}_-1")
                right = boxes.get(f"{prefix}_face{side}_1")
                header = boxes.get(f"{prefix}_header{side}")
                if (key != "nysa" or yaw not in (0, 180) or not (left and right and header)
                        or any(abs(box.z - z) > EPS for box in (left, right, header))
                        or abs(left.x + left.dx - (x - 2)) > EPS
                        or abs(right.x - right.dx - (x + 2)) > EPS
                        or abs(header.x - x) > EPS or abs(header.dx - 2) > EPS
                        or abs(header.y - header.dy - (y + 3)) > EPS):
                    issues.append(f"sample portal lacks its outward-facing 4 x 3 m jamb/header proxies: {line}")
                if side in lab_entrances:
                    issues.append(f"duplicate sample lab entrance: {line}")
                lab_entrances.add(side)
                placed[kind] = i + 1
                continue
            fixed_covers = {"env_nysa_sample_vault_01": "nw_sample_freezer",
                            "env_nysa_spectrometer_01": "nw_sample_lab_stock"}
            proxy_id = fixed_covers.get(kind, f"{kind}_{i}")
            proxy = boxes.get(proxy_id)
            if kind == "env_nysa_spectrometer_01" and (
                key != "nysa" or yaw != 0 or not proxy
                or abs(proxy.dx - 1.25) > EPS or abs(proxy.dy - 1.12) > EPS or abs(proxy.dz - .41) > EPS
            ):
                issues.append(f"spectrometer requires the north-facing 2.50 x 2.24 x .82 m stock cover: {line}")
            if (
                proxy is None
                or abs(proxy.x - x) > EPS
                or abs(proxy.z - z) > EPS
                or abs(proxy.y - proxy.dy - y) > EPS
            ):
                issues.append(f"{kind} {i} has no matching collision proxy")
            placed[kind] = i + 1
    expected_fixtures = 24 if key == "nysa" else 10
    if fixture_count != expected_fixtures or placed.get("salvage") != 2:
        issues.append("missing scenery or lights")
    layers = [
        "core",
        "detail",
        "prop_near",
        "prop_far",
        "salvage_near",
        "salvage_far",
        "atmos",
        "night_lights",
        "sky",
        "sky_night",
    ]
    if key in ("helion", "kairon", "nysa", "khepra", "boreas"):
        if not placed.get("field"):
            issues.append("missing natural model placements")
        layers.extend(["field_near", "field_far"])
    if key == "nysa":
        layers.append("interceptor")
        if placed.get("env_nysa_sample_vault_01") != 1:
            issues.append("expected one sample vault in the north-west laboratory")
        if placed.get("env_nysa_spectrometer_01") != 1:
            issues.append("expected one optical bench in the north-west laboratory")
        if lab_entrances != {-1, 1}:
            issues.append("expected both north-west sample laboratory entrance modules")
    print(f"  {fixture_count} fixtures, placed models: {placed}")
    for layer in layers:
        n = validate_glb(ROOT / f"assets/generated/lore_maps/map_{key}_{layer}.glb")
        print(f"  GLB {layer}: {n} accessors")
    return issues


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("maps", nargs="*", metavar="MAP")
    args = parser.parse_args()
    failures = []
    for key in args.maps or CHECKS:
        if key not in CHECKS:
            parser.error(f"unknown map {key}")
        for issue in validate(key):
            failures.append(f"{key}: {issue}")
    if failures:
        raise SystemExit("\n".join(failures))
