"""Measure the rack's protected and unprotected stereo output in Pedalboard."""
from pathlib import Path
import sys
import mido
import numpy as np
from pedalboard import load_plugin
from scipy.signal import butter, sosfilt

bundle = Path(sys.argv[1]).resolve()
folder = Path(sys.argv[2]) if len(sys.argv)>2 else bundle.parent/"Factory sounds"
preset = folder/"Wide Body 808.vstpreset"
events = []
t = 0.
for m in mido.MidiFile(preset.with_suffix(".mid")):
    t += m.time
    if t >= 7.5:
        break
    if not m.is_meta:
        events.append((bytes(m.bytes()),t))
assert events and events[0][1] == 3.75


def render(sr, mode, block=127, recall=False):
    p=load_plugin(str(bundle))
    p.load_preset(str(preset))
    assert p.bass_anchor=="160 Hz" and p.rack_on
    if mode=="center":
        p.reverb=p.chorus=0.
        p.stereo_width=1.
    if mode in ("center","wide"):
        p.bass_anchor="Off"
    if mode=="bypass":
        p.rack_on=False
    if recall:
        q=load_plugin(str(bundle))
        q.raw_state=p.raw_state
        p=q
        assert p.bass_anchor=="160 Hz"
    y=p(events, duration=7.5,sample_rate=sr,buffer_size=block).T
    assert np.isfinite(y).all() and .001 < np.max(abs(y)) < 1
    return y[round(3.75*sr):].copy()


def bands(x,sr):
    low=sosfilt(butter(6,90,fs=sr,output="sos"),x,axis=0)
    high=sosfilt(butter(6,350,btype="highpass",fs=sr,output="sos"),x,axis=0)
    def db(a):
        return 20*np.log10(max(1.e-9,np.std(a)))
    return np.array([db(low.mean(axis=1)), db((low[:,0]-low[:,1])/2),
                     db((high[:,0]-high[:,1])/2), db(x.mean(axis=1))])


if __name__=="__main__":
    for sr in (44100,48000,96000):
        values={}
        for mode in ("bypass","center","wide","anchor"):
            data=render(sr,mode)
            values[mode]=bands(data,sr)
            print(sr,mode,"low mid, low side, high side, mono RMS dBFS",values[mode].round(2),flush=True)
            if sr==48000 and len(sys.argv)>2:
                data.tofile("build/anchor/"+mode+".f32")
        recalled=render(sr,"anchor",512,True)
        assert np.max(abs(recalled-data)) < 2e-5
        center=values["center"]
        wide=values["wide"]
        anchor=values["anchor"]
        assert wide[0]<center[0]-3
        assert abs(anchor[0]-center[0])<.5
        assert anchor[1]<wide[1]-18
        assert abs(anchor[2]-wide[2])<1
        print(sr,"Hz bottom restored, upper stereo retained, 127/512 recall PASS",flush=True)
