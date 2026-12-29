"""Standard-library validation on the authored world and its catalog."""
import copy
import json
from pathlib import Path
import unittest

from loggiato import NAME
from verify import verify_mesh
from verify_loggiato import verify_loggiato, verify_loggiato_scene


class LoggiatoTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.root=Path(__file__).resolve().parents[3]
        rows=json.loads((cls.root/'configs/assets/nemisis_assets.json').read_bytes())['assets']
        cls.catalog={r['id']:r for r in rows}
        cls.world=json.loads((cls.root/'configs/maps/aurelia-study.world.json').read_bytes())['objects']

    def test_delivery(self):
        verify_loggiato(self.root,self.world,self.catalog,verify_mesh)

    def test_moved_pier_and_missing_pier_are_rejected(self):
        result=copy.deepcopy(self.world)
        post=next(o for o in result if o['id']=='loggiato-belvedere-pier-0-0')
        post['position'][2]=12
        with self.assertRaises(ValueError):
            verify_loggiato_scene(result)
        result=[o for o in self.world if o['id']!='loggiato-belvedere-pier-1-0']
        with self.assertRaises(ValueError):
            verify_loggiato_scene(result)


if __name__=='__main__':
    unittest.main()
