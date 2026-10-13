import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('pack', ROOT / 'scripts/tiny_reader/pack.py')
pack = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pack)

class PackTests(unittest.TestCase):
    def test_starters(self):
        for source in (ROOT / 'data/tiny-stories').glob('*.json'):
            sid, files = pack.pack(source)
            self.assertEqual(len(files), 7)
            self.assertEqual(list(files)[-1], 'manifest.json')
            self.assertEqual(json.loads(files['manifest.json'])['id'], sid)

    def test_invalid(self):
        original = json.loads((ROOT / 'data/tiny-stories/gabriel.json').read_text())
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / 'story.json'
            for field, value in [('id', '../bad'), ('revision', 0), ('pages', []), ('title', 'x'*25), ('cover', '../x.bmp')]:
                obj = dict(original); obj[field] = value; source.write_text(json.dumps(obj))
                with self.assertRaises(ValueError): pack.pack(source)
            original['pages'][0]['image'] = 'missing.bmp'
            source.write_text(json.dumps(original))
            with self.assertRaises(FileNotFoundError): pack.pack(source)

    def test_duplicate_ids(self):
        source = ROOT / 'data/tiny-stories/gabriel.json'
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(ValueError): pack.export([source, source], Path(tmp))

if __name__ == '__main__': unittest.main()
