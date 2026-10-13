#!/usr/bin/env python3
"""Validate and export Tiny Reader v1 folders; optionally generate bundled starters."""
import argparse
import json
from pathlib import Path
import re
import struct

ARTS = ('gabriel', 'unicorn', 'puppy', 'dragon', 'kitten', 'prince', 'witch', 'wolf')
SCENES = ('hello', 'ball', 'roll', 'box', 'friends', 'play', 'hat', 'wind', 'get-hat', 'mat', 'nap')

def text(value, limit):
    return isinstance(value, str) and 0 < len(value) < limit and all(32 <= ord(c) <= 126 for c in value)

def image_name(value):
    return isinstance(value, str) and len(value) < 49 and (not value or re.fullmatch(r'[a-z0-9_-]+\.bmp', value))

def validate_bitmap(path):
    data = path.read_bytes()
    if len(data) < 62 or data[:2] != b'BM': raise ValueError(f'{path}: invalid BMP')
    offset, = struct.unpack_from('<I', data, 10)
    dib, w, h, planes, bpp, compression = struct.unpack_from('<IiiHHI', data, 14)
    if dib != 40 or not (1 <= w <= 792 and 1 <= abs(h) <= 528) or planes != 1 or bpp != 1 or compression:
        raise ValueError(f'{path}: expected uncompressed 1-bit BMP, at most 792x528')
    if offset < 62 or len(data) < offset + ((w + 31) // 32) * 4 * abs(h): raise ValueError(f'{path}: truncated BMP')
    if {data[54:58], data[58:62]} != {b'\0\0\0\0', b'\xff\xff\xff\0'}:
        raise ValueError(f'{path}: palette must be black and white')

def pack(source):
    obj = json.loads(source.read_text(encoding='utf-8'))
    if not isinstance(obj, dict): raise ValueError('Story must be an object')
    sid = obj.get('id', '')
    if not isinstance(sid, str) or not re.fullmatch('[a-z0-9_-]{1,32}', sid): raise ValueError('Invalid story id')
    if type(obj.get('version')) is not int or obj['version'] != 1 or type(obj.get('revision')) is not int or not 1 <= obj['revision'] <= 0xffffffff:
        raise ValueError(f'{sid}: invalid version/revision')
    if not text(obj.get('title'), 25) or obj.get('art') not in ARTS: raise ValueError(f'{sid}: invalid title/art')
    pages = obj.get('pages')
    if not isinstance(pages, list) or not 1 <= len(pages) <= 16: raise ValueError(f'{sid}: expected 1-16 pages')
    files = {}
    for i, page in enumerate(pages, 1):
        if not isinstance(page, dict): raise ValueError(f'{sid} page {i}: expected an object')
        if not text(page.get('text'), 65) or page.get('scene', 'hello') not in SCENES: raise ValueError(f'{sid} page {i}: invalid text/scene')
        # Conservative fit guard for two landscape lines in the large story font.
        if len(page['text'].split()) > 12 or any(len(w) > 14 for w in page['text'].split()):
            raise ValueError(f'{sid} page {i}: shorten the sentence or words')
        out = {'text': page['text'], 'scene': page.get('scene', 'hello')}
        if page.get('image'): out['image'] = page['image']
        if not image_name(page.get('image', '')): raise ValueError(f'{sid} page {i}: invalid image name')
        files[f'{i:02d}.json'] = json.dumps(out, separators=(',', ':')).encode()
    manifest = {k: obj[k] for k in ('version', 'id', 'revision', 'title', 'art')}
    manifest['pages'] = len(pages)
    if not image_name(obj.get('cover', '')): raise ValueError(f'{sid}: invalid cover name')
    if obj.get('cover'): manifest['cover'] = obj['cover']
    images = {p['image'] for p in pages if p.get('image')}
    if obj.get('cover'): images.add(obj['cover'])
    for name in images:
        path = source.parent / name
        validate_bitmap(path)
        files[name] = path.read_bytes()
    files['manifest.json'] = json.dumps(manifest, separators=(',', ':')).encode()
    return sid, files

def export(sources, output, header=None):
    seen = set(); bundled = []
    for source in sources:
        sid, files = pack(source)
        if sid in seen: raise ValueError(f'Duplicate story id: {sid}')
        seen.add(sid)
        folder = output / 'stories' / sid
        folder.mkdir(parents=True, exist_ok=True)
        for name, data in files.items():
            if name.endswith('.json') and len(data) > 1024: raise ValueError(f'{sid}/{name}: JSON too large')
            (folder / name).write_bytes(data)
            if header:
                if not name.endswith('.json'): raise ValueError('Bundled starters use built-in vector scenes')
                bundled.append((f'/stories/{sid}/{name}', data.decode()))
    if header:
        header.parent.mkdir(parents=True, exist_ok=True)
        lines = ['#pragma once', 'struct TinyStarterFile { const char* path; const char* json; };',
                 'static constexpr TinyStarterFile TINY_STARTER_FILES[] = {']
        lines += ['  {' + json.dumps(path) + ', ' + json.dumps(data) + '},' for path, data in bundled]
        lines += ['};', '']
        content = '\n'.join(lines)
        if not header.exists() or header.read_text() != content: header.write_text(content)

if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('sources', nargs='+', type=Path)
    cli.add_argument('--output', type=Path, required=True)
    cli.add_argument('--header', type=Path)
    args = cli.parse_args()
    export(args.sources, args.output, args.header)
