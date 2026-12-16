"""Check local staircase geometry and guide points in a cooked Casa kit."""

import json
import sys
from pathlib import Path


def verify_piano(recipes):
    for name, recipe in recipes.items():
        boxes = {b["id"]: b for b in recipe["boxes"]}
        for level, path in enumerate(recipe["stair_waypoints"]):
            landing = boxes[f"stair-{level}-landing"]
            assert landing["halfExtents"][2] * 2 >= 1.37
            # The west face has two bays and the east face has three.
            # A mirrored pier recipe closes windows on both sides.
            for side, expected_x, bays in ((1, -4.78, 2), (3, 4.78, 3)):
                prefix = f"pier-{level + 1}-{side}-"
                piers = [b for key, b in boxes.items() if key.startswith(prefix)]
                assert len(piers) == bays + 1
                assert all(b["position"][0] == expected_x for b in piers)
            assert len(path) == 18
            for i in range(7):
                for flight in "ab":
                    b = boxes[f"stair-{level}-{flight}-{i}"]
                    assert b["halfExtents"][0] * 2 * 0.9 >= 1.30
                    assert b["halfExtents"][2] * 2 * 0.8667 >= 0.38
                    assert 3.05 / 14 < 0.27
            for waypoint in (path[8], path[9]):
                assert (
                    abs(waypoint[2] - landing["position"][2])
                    < landing["halfExtents"][2]
                )
            a = boxes[f"stair-{level}-a-6"]
            b = boxes[f"stair-{level}-b-0"]
            for step in (a, b):
                gap = (step["position"][2] - step["halfExtents"][2]) - (
                    landing["position"][2] + landing["halfExtents"][2]
                )
                assert -0.01 <= gap <= 0.021, (name, level, gap)
            floor = boxes[f"floor-{level + 1}-2"]
            last = boxes[f"stair-{level}-b-6"]
            gap = (floor["position"][2] - floor["halfExtents"][2]) - (
                last["position"][2] + last["halfExtents"][2]
            )
            assert -0.01 <= gap <= 0.021, (name, level, gap)
            # Player capsule envelope at the authored waypoints, including the
            # narrowest actual placed scale and 5 cm extra head clearance.
            for x, y, z in path:
                for box in recipe["boxes"]:
                    bx, by, bz = box["position"]
                    hx, hy, hz = box["halfExtents"]
                    bottom = by - hy
                    if (
                        abs(x - bx) <= hx + 0.42 / 0.9
                        and abs(z - bz) <= hz + 0.42 / 0.8667
                    ):
                        assert not (y + 0.27 / 0.918 < bottom < y + 1.85 / 0.918), (
                            name,
                            level,
                            box["id"],
                        )
        print(name, len(recipe["stair_waypoints"]), "stairways verified")


if __name__ == "__main__":
    root = Path(sys.argv[1])
    verify_piano(json.loads((root / "collision.json").read_text()))
