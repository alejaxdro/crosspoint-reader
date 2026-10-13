#!/usr/bin/env python3
"""Run Tiny Reader host checks against the installed firmware JSON dependency."""
from pathlib import Path
import subprocess
import tempfile
import sys
ROOT = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix='tiny-reader-tests-') as tmp:
    for name in ('Controls', 'Shelf', 'Story', 'Json', 'Store'):
        binary = str(Path(tmp) / name)
        command = ['g++', '-std=c++20', '-Wall', '-Wextra', '-Werror', '-I.',
                   '-Itest/tiny_reader/stubs', '-I.pio/libdeps/default/ArduinoJson/src',
                   f'test/tiny_reader/{name}Test.cpp']
        if name == 'Store': command += ['src/activities/child/TinyStoryStore.cpp']
        subprocess.run(command + ['-o', binary], cwd=ROOT, check=True)
        subprocess.run([binary] + ([str(Path(tmp) / 'sd')] if name == 'Store' else []), check=True)
    subprocess.run([sys.executable, '-m', 'unittest', 'discover', '-s', 'test/tiny_reader', '-p', 'test_*.py'], cwd=ROOT, check=True)
print('Tiny Reader host checks passed.')
