"""Regression tests for the map values written by NovaCore WorldJson."""

import json
from pathlib import Path
import unittest
from struct import pack, unpack
from unittest.mock import patch

import loggiato
from verify_erba import box_masks, grid_coordinate, safe_cell
from verify_loggiato import verify_loggiato_scene
from world_precision import same_scalar, same_vector


def adjacent(value):
    """Next larger positive float32."""
    bits = unpack("<I", pack("<f", value))[0]
    return unpack("<f", pack("<I", bits + 1))[0]


class StudioPrecisionTests(unittest.TestCase):
    def test_float32_landmarks(self):
        self.assertTrue(same_scalar(0.0900000036, 0.09))
        self.assertFalse(same_scalar(adjacent(0.09), 0.09))
        column = [0.280000001, 2.4000001, 0.280000001]
        self.assertTrue(same_vector(column, [0.28, 2.4, 0.28]))
        self.assertFalse(same_vector([0.28, adjacent(2.4), 0.28], [0.28, 2.4, 0.28]))
        self.assertFalse(same_vector([0.28], [0.28, 2.4, 0.28]))

    def test_grass_cell_touching_wall_end(self):
        wall = {
            "id": "aur-0502",
            "kind": "box",
            "name": "Giardino | Retaining wall",
            "blocksMovement": True,
            "position": [-115, 1.02499998, 18.7000008],
            "halfExtents": [0.5, 1.02499998, 4.30000019],
        }
        # The wall ends at Z = 23. The first grass cell begins at Z = 23.
        self.assertTrue(safe_cell(32, 96, box_masks([wall])))
        wall["position"][2] = adjacent(18.7)
        self.assertFalse(safe_cell(32, 96, box_masks([wall])))
        self.assertEqual(grid_coordinate(adjacent(18.7)), adjacent(18.7))

    def test_loggiato_studio_piers(self):
        root = Path(__file__).resolve().parents[3]
        scene = json.loads((root / "configs/maps/aurelia-study.world.json").read_bytes())["objects"]
        self.assertEqual(len(verify_loggiato_scene(scene)), 6)
        pier = next(o for o in scene if o["id"] == "loggiato-belvedere-pier-0-0")
        for field in ("position", "halfExtents"):
            with self.subTest(field=field), patch.dict(pier, {field: list(pier[field])}):
                pier[field][1] = adjacent(pier[field][1])
                with self.assertRaisesRegex(ValueError, pier["id"] + " " + field):
                    verify_loggiato_scene(scene)

    def test_loggiato_wrong_footing_even_when_map_matches_recipe(self):
        with patch.object(loggiato, "FLOOR", .0603):
            with self.assertRaisesRegex(ValueError, "footing"):
                verify_loggiato_scene(loggiato.objects())


if __name__ == "__main__":
    unittest.main()
