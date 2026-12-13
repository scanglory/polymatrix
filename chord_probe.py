"""Decode isolated, time-aligned release tails. Keep each oscillator separate."""
from pathlib import Path
import argparse
import numpy as np
from scipy.io import wavfile
from voice_capture import decode

def analyze(folder):
    rows=[]
    for i in range(1,5):
        sr,x=wavfile.read(folder/f"Lift-{i}.wav")
        if sr not in (48000,96000) or len(x)<14*sr or x.ndim not in (1,2):
            raise ValueError("Pass an aligned 14 second 48 or 96 kHz WAV")
        if np.issubdtype(x.dtype,np.signedinteger):
            x=x.astype(float)/float(2**(x.dtype.itemsize*8-1))
        if x.ndim==2:
            if x.shape[1]!=2:
                raise ValueError("Expected mono or stereo")
            x=x[:,0]
        if not np.isfinite(x).all() or np.max(abs(x))>=1:
            raise ValueError("Invalid or full-scale recording")
        row=[decode(sr,x,t) for t in (2,3,7,7.5,8,13)]
        rows.append(row)
        print("Oscillator",i,*row)
    return rows

def challenge(plugin,folder):
    import mido
    from pedalboard import load_plugin
    folder.mkdir(exist_ok=True,parents=True)
    events=[]
    t=0
    for msg in mido.MidiFile("build/Reference/Chord-release.mid"):
        t+=msg.time
        if not msg.is_meta:
            events.append((bytes(msg.bytes()),t))
    expected=[["72","72","72","48","48","72"]]+[[k]*6 for k in ("55","60","64")]
    for grouped in (True,False):
        dest=folder/("together" if grouped else "separate")
        dest.mkdir(exist_ok=True)
        for i in range(1,5):
            p=load_plugin(str(plugin.resolve()))
            p.voice_mode,p.voice_allocation="Four notes","Reset + recall"
            p.wave,p.detune,p.amp_sustain,p.release="Triangle",0.,1.,1000.
            p.release_chord=grouped
            for j in range(1,5):
                setattr(p,f"osc_{j}_level",.5 if i==j else 0.)
            y=p(events,duration=14.,sample_rate=48000,buffer_size=240)[0]
            wavfile.write(dest/f"Lift-{i}.wav",48000,y)
        rows=analyze(dest)
        if grouped:
            assert rows==expected,rows
        else:
            assert all(r[0]==e[0] and r[3]==e[3] for r,e in zip(rows,expected))
            assert any(r[1]!=e[1] and r[5]!=e[5] for r,e in zip(rows,expected))
    print("Grouped chord, early fifth-key release, sustain and legacy negative control PASS")

if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("folder",type=Path)
    parser.add_argument("--software",type=Path)
    args=parser.parse_args()
    print("MIDI pitch at steal, chord tail, steal, restored, restored tail, pedal tail")
    if args.software:
        challenge(args.software,args.folder)
    else:
        analyze(args.folder)
