"""Verify the offline Studio selection, rights metadata and runtime payloads."""

import hashlib
import json
from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[2]
MANIFEST = ROOT / "configs/assets/nemisis_assets.json"
PACKS = {"architecture", "botany", "industrial", "terrain_hd", "undergrowth"}


def read(path):
    return json.loads(path.read_bytes())


class LandscapeCatalog(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.records = read(MANIFEST)["assets"]
        cls.by_id = {entry["id"]: entry for entry in cls.records}

    def test_browser_groups(self):
        self.assertEqual(len(self.records), len(self.by_id))
        for record in self.records:
            with self.subTest(asset=record["id"]):
                groups = [tag[9:] for tag in record.get("tags", []) if tag.startswith("category:")]
                self.assertEqual(len(groups), 1)
                self.assertLessEqual(groups[0].count("/"), 1)
                for component in groups[0].split("/"):
                    self.assertTrue(component and component.strip() == component)
                    self.assertNotIn("##", component)

    def test_object_groups(self):
        for record in self.records:
            with self.subTest(asset=record["id"]):
                labels = [tag[7:] for tag in record["tags"] if tag.startswith("object:")]
                self.assertEqual(len(labels), 1)
                self.assertRegex(labels[0], r"^[A-Z][a-z]+(?: [a-z]+)*$")
                if "hedge" in record["tags"]:
                    self.assertEqual(labels, ["Hedges"])

    def test_pack_identity(self):
        seen = set()
        for entry in self.records:
            name = Path(entry.get("cooked", ""))
            if len(name.parts) < 4 or name.parts[:2] != ("assets", "generated") or name.parts[2] not in PACKS:
                continue
            with self.subTest(asset=entry["id"]):
                seen.add(name.parts[2])
                file = (ROOT / name).resolve(strict=True)
                self.assertTrue(file.is_relative_to(ROOT))
                self.assertEqual(file.stat().st_size, entry["estimated_bytes"])
                digest = hashlib.sha256(file.read_bytes()).hexdigest()
                if entry["kind"] == "texture":
                    self.assertEqual(name.parts[2], "terrain_hd")
                    key = "env_" + entry["id"].removeprefix("tex_").removesuffix("_basecolor")
                    module = ROOT / self.by_id[key]["cooked"]
                    self.assertEqual(read(module.with_suffix(".metadata.json"))["basecolor_sha256"], digest)
                    continue
                metadata = read(file.with_suffix(".metadata.json"))
                self.assertEqual(metadata["id"], entry["id"])
                if entry["id"] == "env_thd_pond_water":
                    self.assertEqual(metadata["external_assets"], [])
                    self.assertEqual(metadata["provenance"], "original procedural material and mesh")
                    cook = (ROOT / metadata["source"]).read_bytes().replace(b"\r\n", b"\n")
                    self.assertEqual(metadata["source_sha256"], hashlib.sha256(cook).hexdigest())
                else:
                    self.assertEqual(metadata["license"], "CC0-1.0")
                self.assertEqual(metadata["runtime_up_axis"], "Y")
                self.assertEqual(metadata["sha256"], digest)
        self.assertEqual(seen, PACKS)

    def test_meadow_spacing(self):
        meadow = read(ROOT / "configs/maps/cedarwatch-meadow.world.json")
        occupied = set()
        levels = set()
        for item in meadow["objects"]:
            asset = item.get("assetId", "")
            if not asset.startswith("env_botany_meadow_mat_1m"):
                continue
            x, _, z = item["position"]
            self.assertNotIn((x, z), occupied)
            self.assertEqual(item["scale"], [1, 1, 1])
            self.assertEqual(item["rotationDegrees"][1] % 90, 0)
            occupied.add((x, z))
            levels.add(asset)
        self.assertEqual(len(levels), 3)
        for key in levels:
            payload = ROOT / self.by_id[key]["cooked"]
            self.assertEqual(read(payload.with_suffix(".metadata.json"))["placement_spacing_m"], [1, 1])


if __name__ == "__main__":
    unittest.main()
