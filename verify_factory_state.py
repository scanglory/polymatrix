"""Refresh staged Bentriarch factory states only after checking recall and audio."""
from pathlib import Path
import sys
import mido
import numpy as np
from pedalboard import load_plugin


def verify(folder):
    plugin = str((folder / "Bentriarch.vst3").resolve())
    presets = sorted((folder / "Factory sounds").glob("*.vstpreset"))
    if len(presets) != 20:
        raise ValueError("Expected the complete 20-preset bank")
    updates = {}
    for preset in presets:
        original = preset.read_bytes()
        a, b = load_plugin(plugin), load_plugin(plugin)
        if original[:4] != b"VST3" or original[8:40] != a.preset_data[8:40]:
            raise ValueError(f"Foreign preset {preset}")
        a.preset_data = original
        updated = a.preset_data
        b.preset_data = updated
        if b.preset_data != updated:
            raise ValueError(f"Unstable preset {preset}")
        events, clock = [], 0.
        for msg in mido.MidiFile(preset.with_suffix(".mid")):
            clock += msg.time
            if clock >= 6:
                break
            if not msg.is_meta:
                events.append((bytes(msg.bytes()), clock))
        x, y = [p(events, duration=6., sample_rate=48000, buffer_size=127) for p in (a,b)]
        if not np.isfinite(x).all() or np.std(x) < .0001 or not np.array_equal(x, y):
            raise ValueError(f"Audio changed for {preset}")
        if updated != original:
            updates[preset] = updated
        print(preset.stem, "stable state and identical six-second render PASS", flush=True)
    for preset, data in updates.items():
        preset.write_bytes(data)
    print(f"Refreshed {len(updates)} of {len(presets)} staged presets")


if __name__ == "__main__":
    verify(Path(sys.argv[1]))
