"""Verify nominal metre cells independently of grass patch IDs and packing."""
import hashlib
import json
import unittest

from erba import placements_for
from verify_erba import WORLD, verify_placements


class ErbaTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        landscape = json.loads(WORLD.read_bytes())["objects"]
        cls.base = [o for o in landscape if not o["id"].startswith("aur-erba-")]
        cls.mats = [o for o in landscape if o["id"].startswith("aur-erba-")]

    def test_repacking_preserves_the_full_grid(self):
        # Generate from obstacles alone. Pin all 96 x 146 bytes in X-major order.
        fresh = placements_for(self.base)
        self.assertEqual(placements_for([*self.base, *self.mats], repack=True), fresh)
        generated = verify_placements(fresh, self.base)
        grid = bytes((i, j) in generated for i in range(96) for j in range(146))
        self.assertEqual(len(generated), 8645)
        self.assertEqual(hashlib.sha256(grid).hexdigest(),
                         "2392786c66f36b7b2cd342fa5af3ce5b629eb794d244afd7f772d13b8886688f")
        self.assertEqual(verify_placements(self.mats, self.base), generated)

    def test_missing_single_grass_cell(self):
        single = next(o for o in self.mats if o["assetId"] == "env_aur_erba_1m"
                      and o["scale"] == [1, 1, 1])
        mats = [o for o in self.mats if o is not single]
        with self.assertRaisesRegex(AssertionError, "Missing 1 eligible cell"):
            verify_placements(mats, self.base)

    def test_existing_studio_packing_survives_only_after_validation(self):
        self.assertEqual(placements_for([*self.base, *self.mats]), self.mats)
        with self.assertRaisesRegex(AssertionError, "Missing"):
            placements_for([*self.base, *self.mats[1:]])
        for change in (dict(id=self.mats[1]["id"]), dict(assetId="env_false_4m"), dict(blocksMovement=True)):
            with self.subTest(change=change), self.assertRaises(AssertionError):
                placements_for([*self.base, dict(self.mats[0], **change), *self.mats[1:]])

    def test_reserved_approaches_reject_new_grass(self):
        for x, z in ((-68.5, -36.5), (-60.5, -35.5), (-60.5, -23.5),
                     (-60.5, 6.5), (-61.5, -43.5)):
            mat = dict(id="aur-erba-test-grass", kind="mesh", assetId="env_aur_erba_1m", position=[x, .022, z],
                       scale=[1, 1, 1], rotationDegrees=[0, 0, 0])
            with self.subTest(x=x, z=z), self.assertRaisesRegex(AssertionError, "test-grass enters excluded"):
                verify_placements([mat, *self.mats], self.base)


if __name__ == "__main__":
    unittest.main()
