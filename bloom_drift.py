"""Compare sustained level movement on the full Filter Bloom timeline."""
import csv
import hashlib
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin
from scipy.io import wavfile
from scipy.signal import resample_poly
from blind_test import player
from bloom_patch import digest, program
from rack_compare import compare, measure

session, bundle = map(Path, sys.argv[1:])
assert hashlib.sha256(session.read_bytes()).hexdigest() == digest
sr, ref = wavfile.read(session)
assert sr == 44100 and ref.shape == (4873050, 2)
with open('evidence/bloom-notes.csv') as f:
    notes = list(csv.DictReader(f))
assert len(notes) == 19
events = []
for i, row in enumerate(notes):
    t = float(row['start_s'])
    assert float(row['end_s']) - t > 4.5
    for status, vel, offset in [(144, 100, 0), (128, 0, 4.5)]:
        events.append((bytes([status, 24+4*i, vel]), (round((t+offset)*sr)+.25)/sr))

def render(organic, amount, block, seconds):
    unit = load_plugin(str(bundle.resolve()))
    program(unit)
    unit.oscillator_drift = amount
    unit.organic_drift = organic
    replay = load_plugin(str(bundle.resolve()))
    replay.preset_data = unit.preset_data
    assert bool(replay.organic_drift) == organic
    x = replay([e for e in events if e[1]<seconds], duration=seconds,
               sample_rate=sr, buffer_size=block).T
    assert np.isfinite(x).all() and .001 < abs(x).max() < 1
    return x

assert np.array_equal(render(False, 0., 512, 4), render(True, 0., 512, 4))
modes = ['Repeating', 'Organic']
takes = [ref]
for organic in [False, True]:
    take = render(organic, 4., 512, len(ref)/sr)
    assert take.shape == ref.shape
    replay = render(organic, 4., 127, len(ref)/sr)
    assert np.array_equal(take, replay), abs(take-replay).max()
    takes.append(take)
assert not np.array_equal(*takes[1:])

def motion(x):
    power = np.mean(x[2*sr:].reshape(40, sr//20, 2)**2, axis=(1,2))
    assert power.min() > 1e-12
    return np.std(10*np.log10(power))

rows = []
pairs = [[], []]
for row in notes:
    start = round(float(row['start_s'])*sr)
    clips = [x[start:start+4*sr].astype(float) for x in takes]
    rows.append([row['note'], *[round(float(motion(x)), 5) for x in clips]])
    if row['note'] in ('C3','C4','C5'):
        audio = [resample_poly(x,160,147,axis=0) for x in clips]
        for x in audio:
            x[:480] *= np.linspace(0,1,480)[:,None]
            x[-2400:] *= np.linspace(1,0,2400)[:,None]
        for group, est in zip(pairs, audio[1:]):
            pair, _ = compare([audio[0].copy(), est])
            levels = [measure(np.rint(x*32767)/32767) for x in pair]
            assert abs(levels[0][0]-levels[1][0]) < .1 and max(m[1] for m in levels) < -1
            group.append(pair)
target = Path('build/bloom')
target.mkdir(exist_ok=True, parents=True)
for i, mode in enumerate(modes):
    page, key = player(pairs[i])
    page = page.replace('Listen to A and B,', f'Filter Bloom vs {mode} drift. Estimated patch, unknown recording chain. Listen to A and B,')
    (target/f'{mode}-ABX.html').write_text(page)
    print(mode, 'median absolute difference in level variation (dB)',
          np.median([abs(r[1]-r[i+2]) for r in rows]), key)
with open('evidence/bloom-drift.csv','w') as f:
    writer = csv.writer(f, lineterminator='\n')
    writer.writerow(['note','session_sd_db','repeating_sd_db','organic_sd_db'])
    writer.writerows(rows)
