"""Validate the full offline payload and every city glyph, without the Internet."""
import gzip
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
subprocess.run([sys.executable, 'tools/generate_city_catalog.py', '--check'], cwd=ROOT, check=True)
raw = gzip.decompress((ROOT / 'main/apps/home/cities.json.gz').read_bytes())
rows = json.loads(raw)
assert rows == json.loads((ROOT / 'main/apps/home/cities.json').read_text('utf-8'))
assert len({r[0] for r in rows}) == len(rows)
assert {r[4] for r in rows} == {'England', 'Scotland', 'Wales', 'Northern Ireland'}
assert {r[6] for r in rows} == {'GB'}
for key, maximum in ((1,47),(4,31),(5,47)):
    assert all(len(r[key].encode('utf-8')) <= maximum for r in rows)
assert all(49 <= r[2] <= 61 and -9 <= r[3] <= 2 for r in rows)
glyphs = {int(c,16) for c in re.findall(r'/\* U\+([0-9A-Fa-f]{4,6})',
                                     (ROOT/'main/fonts/buddy_font_16.c').read_text('utf-8'))}
glyphs |= set(range(0x20, 0x7f))  # ASCII is a contiguous range in buddy_font_16
missing = {c for r in rows for c in r[1]+r[4]+r[5] if ord(c) not in glyphs}
assert not missing, f'missing city glyphs: {missing}'
assert rows[0][1:] == ['London', 51.5085, -0.1257, 'England', 'London', 'GB']
croydon = next(r for r in rows if r[1] == 'Croydon')
assert croydon[5] == 'London', 'Greater London places use London for radio'
assert sum(r[1] == 'Newport' for r in rows) == 2, 'same name in two regions keeps both'
print(f'Offline catalog: {len(rows)} UK places, all coordinates/ids/profile bounds and city glyphs: PASS')
