"""Verify that each characterization route exercises its stated movement transition."""

import csv
import io
import subprocess
import sys


def capture():
    result = subprocess.run(sys.argv[1:], check=True, capture_output=True, text=True)
    return list(csv.DictReader(io.StringIO(result.stdout)))


def main():
    rows = capture()
    routes = {route: [row for row in rows if row["route"] == route]
              for route in ("stop", "reverse", "jump", "slide", "wall", "mantle")}
    assert len(rows) == 900
    for route in routes.values():
        assert [int(row["tick"]) for row in route] == list(range(1, 151))
    assert float(routes["stop"][44]["vz_mps"]) > 0
    assert float(routes["stop"][-1]["vz_mps"]) == 0
    assert float(routes["reverse"][-1]["vz_mps"]) < 0
    assert max(float(row["y_m"]) for row in routes["jump"]) > 0
    assert routes["jump"][-1]["ground_id"] == "lab_floor"
    assert any(row["clip"] == "slide" for row in routes["slide"])
    slide = routes["slide"]
    last_slide = max(index for index, row in enumerate(slide) if row["clip"] == "slide")
    assert any(row["crouched"] == "1" and row["clip"] == "crouch" for row in slide[last_slide + 1:])
    assert slide[-1]["crouched"] == "0" and float(slide[-1]["crouch_alpha"]) == 0
    assert any(row["clip"] == "mantle" for row in routes["mantle"])
    assert routes["mantle"][-1]["ground_id"] == "ledge_training_mid"
    assert any(row["wall_id"] == "wallrun_left_panel_a" and row["clip"] == "wallrun" for row in routes["wall"])
    assert sum(int(row["wall_jump"]) for row in routes["wall"]) == 1
    assert sum(int(row["platform_throw"]) for row in routes["wall"]) == 1
    repeat = capture()
    for run in (rows, repeat):
        for row in run:
            del row["motor_us"], row["animation_state_us"]
    assert rows == repeat


if __name__ == "__main__":
    main()
