"""Regression cases for the Logge supports in the canonical Aurelia scene."""

import json
import unittest
from pathlib import Path

from verify_logge import verify_placements


class LoggeTests(unittest.TestCase):
    def setUp(self):
        path = (
            Path(__file__).resolve().parents[3]
            / "configs/maps/aurelia-study.world.json"
        )
        self.objects = json.loads(path.read_bytes())["objects"]
        self.scene = {o["id"]: o for o in self.objects}

    def test_supports(self):
        verify_placements(self.objects)

    def test_placements(self):
        for name, attribute, value, message in [
            ("lg-rosa-3-1", "position", [0, 0, 0], "climbing rose"),
            ("lg-iris-04", "position", [-97, 0.01, -29], "shoreline"),
            ("lg-vic-teatro-upper-bench-1-1", "scale", [5, 1, 1], "off cushion"),
            ("lg-vic-serra-sud", "position", [8, 7, 9], "bracket attachment"),
            ("lg-via-clock-04", "position", [132, 1.9, 45.025], "headroom"),
            ("lg-via-selci-10", "position", [-4.5, 0.4, 71], "drain height"),
        ]:
            with self.subTest(name=name):
                obj = self.scene[name]
                original = obj[attribute]
                try:
                    obj[attribute] = value
                    with self.assertRaisesRegex(ValueError, message):
                        verify_placements(self.objects)
                finally:
                    obj[attribute] = original

    def test_drain_off_route(self):
        self.scene["lg-via-selci-10"]["position"] = [-198, 0.004, 75]
        with self.assertRaisesRegex(ValueError, "off route"):
            verify_placements(self.objects)

    def test_complete_sets(self):
        for name in (
            "lg-vic-tintore-nord",
            "lg-vic-teatro-upper-bench-1-1",
            "lg-via-selci-02",
            "lg-via-clock-01",
            "lg-iris-08",
        ):
            with (
                self.subTest(name=name),
                self.assertRaisesRegex(ValueError, "incomplete"),
            ):
                verify_placements([o for o in self.objects if o["id"] != name])


if __name__ == "__main__":
    unittest.main()
