"""Render overlapping piano-roll and keyboard notes through an actual VST3."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin

bundle = str(Path(sys.argv[1]).resolve())
on, off = (144,57,100), (128,57,0)
other, up = (159,57,95), (143,57,0)
down, lift = (176,64,127), (176,64,0)
cases = {
    "double": [on,on,off,off],
    "zero velocity": [on,on,(144,57,0),off],
    "triple": [on,on,on,off,off,off],
    "two channels": [on,other,off,up],
    "unmatched": [on,up,up,off],
    "pedal up under key": [on,on,down,off,lift,off],
    "sustained": [on,down,other,off,up,lift],
    "independent pedals": [other,down,off,up],
    "panic": [on,on,off,(176,123,0)],
}
for sr in (44100,48000,96000):
    for mode in ("Mono","Duo","Four notes","Arp"):
        p = load_plugin(bundle)
        p.wave, p.detune, p.amp_sustain, p.release = "Triangle", 0., 1., 10.
        p.voice_mode = "Mono" if mode == "Arp" else mode
        p.arpeggiator = mode == "Arp"
        for name, events in cases.items():
            times = np.linspace(.05,.4,len(events)-1).tolist()+[.8]
            midi = [(bytes(e),t) for e,t in zip(events,times)]
            for block in (127,512):
                x = p(midi,duration=1.15,sample_rate=sr,buffer_size=block)[0]
                assert np.isfinite(x).all()
                held = np.std(x[int(.52*sr):int(.79*sr)])
                tail = np.max(abs(x[sr:]))
                assert held > .001 and tail < .0001, (sr,mode,name,block,held,tail)
        print(sr, mode, len(cases)*2, "overlap, pedal and release renders PASS")

    # A duplicated low key loses its slot to a fifth pitch. Releasing one
    # copy should leave it eligible to return when that fifth key lifts.
    p = load_plugin(bundle)
    p.wave, p.detune, p.amp_sustain, p.release = "Triangle", 0., 1., 10.
    p.voice_mode = "Four notes"
    p.osc_1_level, p.osc_2_level, p.osc_3_level, p.osc_4_level = .6,0.,0.,0.
    keys = [48,48,55,60,64,72]
    midi = [(bytes([144,k,100]),.05+i*.05) for i,k in enumerate(keys)]
    midi += [(bytes([128,k,0]),t) for k,t in
             [(48,.45),(72,.7),(48,1.1),(55,1.4),(60,1.45),(64,1.5)]]
    for policy in ("Reset","Reset + recall"):
        p.voice_allocation = policy
        x = p(midi,duration=1.8,sample_rate=sr,buffer_size=127)[0]
        for start,hz in [(.49,523),(.8,131 if policy.endswith("recall") else 0),(1.18,0)]:
            window = x[int(sr*start):int(sr*(start+.19))]
            if hz:
                peak = np.argmax(abs(np.fft.rfft(window*np.hanning(len(window)),n=sr)))
                assert np.std(window) > .001 and abs(peak-hz) < 4, (sr,policy,start,peak)
            else:
                assert np.std(window) < .0001, (sr,policy,start,np.std(window))
    print(sr, "Hz fifth-note steal, duplicate-key recall and final release PASS")
