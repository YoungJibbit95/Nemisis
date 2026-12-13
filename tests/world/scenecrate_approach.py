"""Check the first-person approach in both cooked building examples."""
import hashlib
import json
from pathlib import Path


def check(path):
    objects = json.loads(path.read_text(encoding="utf-8"))["objects"]
    spawn, = [obj for obj in objects if obj.get("markerType") == "spawn"]
    building, = [obj for obj in objects if obj["id"] == "building"]
    x, floor, z = spawn["position"]
    bx, _, bz = building["position"]
    # PlayerView at zero yaw looks down +Z. Both source doorways face local +Z.
    if not (x == bx and z < bz and building["rotationDegrees"] == [0, 180, 0]):
        raise ValueError(f"{path.name}: the player must start facing the doorway")

    # Sweep an upright 0.42 m radius corridor from the spawn to the room centre.
    # This catches a rotated building with the old rear-wall collider still in front.
    for obj in objects:
        if not obj.get("blocksMovement"):
            continue
        cx, cy, cz = obj["position"]
        hx, hy, hz = obj["halfExtents"]
        if cy + hy <= floor + 0.001 or cy - hy >= floor + 1.8:
            continue
        if abs(cx - x) < hx + 0.42 and cz + hz > z - 0.42 and cz - hz < bz + 0.42:
            raise ValueError(f"{path.name}: blocked approach at {obj['id']}")


if __name__ == "__main__":
    root = Path(__file__).resolve().parents[2]
    manifest = json.loads((root / "tools/assets/scenecrate_sources.json").read_text(encoding="utf-8"))
    expected = {item["name"]: item["world_sha256"] for item in manifest["sources"]}
    for name in ("cedarwatch-cabin", "sunward-outpost"):
        path = root / "configs/maps" / (name + ".world.json")
        check(path)
        if hashlib.sha256(path.read_bytes()).hexdigest() != expected[name]:
            raise ValueError(f"{path.name}: check the cook and its recorded world digest")
