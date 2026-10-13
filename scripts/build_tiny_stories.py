"""Build the bundled starter packs from the same sources as SD exports."""
from pathlib import Path
import importlib.util

Import('env')
root = Path(env['PROJECT_DIR'])
spec = importlib.util.spec_from_file_location('tiny_pack', root / 'scripts/tiny_reader/pack.py')
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
module.export(sorted((root / 'data/tiny-stories').glob('*.json')),
              root / 'build/tiny-reader-stories', root / 'src/activities/child/TinyStarterStories.generated.h')
