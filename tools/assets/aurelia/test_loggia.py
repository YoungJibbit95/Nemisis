"""Loggia delle Ore regressions, run directly on the current Studio map."""

import json
import unittest
from pathlib import Path

from verify_loggia import FIXED, verify_loggia
from verify_sentieri import verify_sentieri


class LoggiaTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        path = Path(__file__).resolve().parents[3] / "configs/maps/aurelia-study.world.json"
        cls.original = json.loads(path.read_bytes())["objects"]

    def setUp(self):
        # Replace complete fields, never mutate vectors shared with the fixture.
        self.objects = [dict(obj) for obj in self.original]
        self.scene = {obj["id"]: obj for obj in self.objects}

    def test_complete_scene(self):
        self.assertEqual(len(FIXED), 38)
        verify_sentieri(self.objects)

    def test_reverting_whole_kit_does_not_restore_old_budget(self):
        with self.assertRaisesRegex(ValueError, "Loggia"):
            verify_sentieri([o for o in self.objects if o["id"] not in FIXED])

    def test_equal_count_substitute_for_any_solid(self):
        for key in FIXED:
            with self.subTest(key=key):
                self.scene[key]["id"] = "unrelated-solid"
                with self.assertRaisesRegex(ValueError, key):
                    verify_loggia(self.objects)
                self.scene[key]["id"] = key

    def test_old_city_budget_still_applies(self):
        self.objects.append(dict(self.scene["obj-0193"], id="unrelated-solid"))
        with self.assertRaisesRegex(ValueError, "Unexpected city or park"):
            verify_sentieri(self.objects)

    def test_duplicate_identity(self):
        self.objects.append(self.scene["a13-ara"])
        with self.assertRaisesRegex(ValueError, "duplicate"):
            verify_loggia(self.objects)

    def test_changed_shape_or_registration(self):
        for key, field, value in (
            ("a13-sud1-base", "blocksMovement", False),
            ("a13-nord1-capitello", "position", [10.6, 2.92, -11.4]),
            ("a13-sud2-pilastro", "kind", "mesh"),
            ("a13-tetto", "halfExtents", [3.855, 0.13, 4.045]),
            ("cf-architrave", "position", [-56, 4.55, -35]),
            ("obj-0530", "halfExtents", [0.22, 3.4, 3.5]),
            ("cf-pietra", "position", [-48, 0.04, -35]),
            ("ms-pensione-pietra", "halfExtents", [8.72, 0.04, 7.72]),
            ("ms-stampa-est", "halfExtents", [0.32, 0.95, 1.65]),
            ("a13-volta-2", "rotationDegrees", [0, 90, 0]),
            ("a13-nord-arco2", "scale", [0.8, 0.6, 0.8]),
            ("a13-sud-ora", "position", [17, 2, -3.38]),
            ("a13-busto", "assetId", "env_aur_arch"),
            ("a13-crollo", "position", [21.65, 0, -7.85]),
            ("aur-via-sole-core", "position", [47.2, 0.35, -15]),
            ("aur-via-sole", "rotationDegrees", [0, 0, 0]),
            ("obj-0537", "position", [-48, 1.81, -42.2]),
            ("cf-quadro", "position", [-48.21, 1.067, -35.18]),
            ("ms-ciclo-borsa", "position", [18.2, 1.95, 39]),
            ("a13-cassa", "scale", [2, 2, 2]),
            ("ms-ottica-studio", "blocksMovement", True),
        ):
            with self.subTest(key=key):
                obj = self.scene[key]
                before = obj.copy()
                obj[field] = value
                with self.assertRaisesRegex(ValueError, key):
                    verify_loggia(self.objects)
                obj.clear()
                obj.update(before)

    def test_blocking_either_lane_or_door(self):
        for x, z in ((13, -9.75), (13, -6.2), (15.26, -11.4), (-56, -35), (52, 0)):
            with self.subTest(x=x, z=z):
                self.scene["obj-0193"]["position"] = [x, 0.52, z]
                with self.assertRaisesRegex(ValueError, "blocked at obj-0193"):
                    verify_loggia(self.objects)

    def test_nonblocking_shutter_in_a_walkable_opening(self):
        for x, z in ((-25, -35), (18, -51), (22, 51), (-45, 65), (45, -68),
                     (-25, 35), (-48, -41.5), (-56, -35)):
            with self.subTest(x=x, z=z):
                self.scene["obj-0519"]["position"] = [x, 2, z]
                with self.assertRaisesRegex(ValueError, "opening.*obj-0519"):
                    verify_loggia(self.objects)

    def test_loss_of_sightline_break(self):
        for key in ("obj-0832", "obj-0195"):
            with self.subTest(key=key):
                obj = self.scene[key]
                previous = obj["position"]
                obj["position"] = [8, 1, 7]
                with self.assertRaisesRegex(ValueError, "sightline"):
                    verify_loggia(self.objects)
                obj["position"] = previous


if __name__ == "__main__":
    unittest.main()
