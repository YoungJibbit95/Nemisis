"""Park clearance and paving regressions on the authored Aurelia map."""

import json
import unittest
from pathlib import Path

from verify_erba import box_masks, safe_cell
from verify_sentieri import (
    check_bridge_approaches,
    check_gallery_stairs,
    check_park_clearance,
    check_seating,
    check_street_tables,
)


class SentieriTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        root = Path(__file__).resolve().parents[3]
        objects = json.loads((root / "configs/maps/aurelia-study.world.json").read_bytes())["objects"]
        cls.scene = {obj["id"]: obj for obj in objects}

    def test_complete_scene(self):
        check_park_clearance(self.scene.values())
        check_seating(self.scene)
        check_street_tables(self.scene)
        self.assertEqual(len(check_bridge_approaches(self.scene)), 4)
        self.assertEqual(len(check_gallery_stairs(self.scene)), 18)

    def test_park_side_lanes(self):
        # Clear centre, blocked shoulder. A narrow central ray misses all three.
        for key, position in (
            ("log-luce-00-ferro", [-96, 1, -28]),
            ("log-petali-00", [-62, 0, -34]),
            ("log-sosta-00", [-47, 0, 8]),
        ):
            with self.subTest(key=key):
                with self.assertRaisesRegex(ValueError, key):
                    check_park_clearance([dict(self.scene[key], position=position)])

    def test_visible_panel_without_collision(self):
        panel = dict(self.scene["obj-0028"], position=[-80, 1.3, -18],
                     halfExtents=[.03, .4, .4], blocksMovement=False)
        with self.assertRaisesRegex(ValueError, "visual obstruction"):
            check_park_clearance([panel])
        check_park_clearance([dict(panel, position=[-80, 3, -18])])

    def test_seating_stays_together(self):
        for key in ("log-sosta-01-seduta", "log-sosta-01-spalliera", "sosta-pietra-01"):
            with self.subTest(key=key):
                changed = dict(self.scene[key], position=[0, 0, 0])
                with self.assertRaisesRegex(ValueError, "log-sosta-01"):
                    check_seating({**self.scene, key: changed})

    def test_lost_stair_support(self):
        for name, verify in (
            ("ponte-soglia-nord-1", check_bridge_approaches),
            ("ponte-soglia-sud-2", check_bridge_approaches),
            ("gal-scala-nord-02", check_gallery_stairs),
            ("obj-0996", check_gallery_stairs),
        ):
            with self.subTest(name=name):
                for replacement in ({}, dict(self.scene[name], blocksMovement=False),
                                    dict(self.scene[name], halfExtents=[.5, .5, .5])):
                    with self.assertRaisesRegex(ValueError, name):
                        verify({**self.scene, name: replacement})

    def test_artwork_needs_its_table(self):
        for key in ("quart-fioraio-studio", "quart-pietra-tavolo"):
            with self.subTest(key=key):
                with self.assertRaisesRegex(ValueError, key):
                    check_street_tables({**self.scene, key: dict(self.scene[key], position=[0, 0, 0])})

    def test_paving_mask_uses_the_rotated_footprint(self):
        paving = dict(id="test-paving", kind="mesh", assetId="env_aur_rione_selciato",
                      position=[-61, .016, -35], rotationDegrees=[0, 0, 0], scale=[1, 1, .25])
        # Cell centre at (-59.5, -34.5). Rotating the long side releases it.
        self.assertFalse(safe_cell(87, 38, box_masks([paving])))
        self.assertTrue(safe_cell(87, 38, box_masks([dict(paving, rotationDegrees=[0, 90, 0])])))


if __name__ == "__main__":
    unittest.main()
