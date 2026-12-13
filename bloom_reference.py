"""Analyze semi-oddular's public Filter Bloom session locally, outside calibration intake."""
import csv
import hashlib
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin
from scipy.io import wavfile
from scipy.signal import resample_poly
from blind_test import player
from rack_compare import compare, measure, rate

digest='6355585909f263ea4e83c6f627661a6181c5ab30334843ea3701b222000e144b'
target=Path('build/bloom')
target.mkdir(exist_ok=True,parents=True)
session=Path(sys.argv[1])
if hashlib.sha256(session.read_bytes()).hexdigest()!=digest:
    raise ValueError('Expected the original Filter Bloom all notes session')
sr,a=wavfile.read(session)
assert sr==44100 and a.dtype==np.float32 and a.shape==(4873050,2)
assert np.isfinite(a).all() and abs(a).max()<1
print('Source SHA-256',digest)
print('Stereo float32',sr,'Hz',len(a)/sr,'seconds. Absolute peak',abs(a).max())
rms=np.sqrt(np.mean(a.reshape(-1,441,2)**2,(1,2)))
def spans(db):
    edges=np.diff(np.r_[0,rms>10**(db/20),0])
    return [(int(i),int(j)) for i,j in zip(np.flatnonzero(edges==1),np.flatnonzero(edges==-1)) if j-i>=500]
notes=spans(-43)
for db in [-55,-43,-32]:
    check=spans(db)
    assert len(check)==19 and np.max(np.abs(np.subtract(check,notes)))<=10
print('19 separated notes at three thresholds. Onsets use 10 ms RMS above -43 dBFS.')

def profile(x):
    # Equal windows, stereo power sum avoids mid-channel cancellation.
    frames=x.reshape(16,rate//4,2)
    power=np.sum(abs(np.fft.rfft(frames*np.hanning(rate//4)[None,:,None],axis=1))**2,axis=2)
    hz=np.arange(power.shape[1])*4
    centroid=(power*hz).sum(1)/power.sum(1)
    return centroid

def program(p):
    # One exploratory patch across the keyboard. Actual settings are unknown.
    p.voice_mode='Mono'
    p.detune=0.
    for i,(foot,tune,level) in enumerate([('16 ft',0,.45),('8 ft',-6,.9),('8 ft',1,.63),('4 ft',-13,.66)],1):
        setattr(p,f'osc_{i}_range',foot)
        setattr(p,f'osc_{i}_tune',float(tune))
        setattr(p,f'osc_{i}_level',level)
    p.cutoff=336.
    p.key_tracking=.35
    p.filter_amount=4.15
    p.filter_attack=1160.
    p.filter_decay=2050.
    p.filter_sustain=0.
    p.resonance=.31
    p.spacing=.62
    p.amp_sustain=.8
    p.attack=38.

bundle=str(Path(sys.argv[2]).resolve())
synth=load_plugin(bundle)
program(synth)
preset=synth.preset_data
(target/'Bloom Estimate.vstpreset').write_bytes(preset)
pairs=[]
rows=[]
for n,(start,end) in enumerate(notes):
    midi=24+4*n
    label=('C','E','G#')[n%3]+str(1+n//3)
    ref=resample_poly(a[start*441:(start+400)*441].astype(float),160,147,axis=0)
    freq=440*2**((midi-69)/12)
    power=np.sum(abs(np.fft.rfft(ref[rate:]*np.hanning(rate*3)[:,None],axis=0))**2,axis=1)
    # Verify a spectral line near each filename pitch, without claiming it is the fundamental.
    bins=np.arange(int(freq*.975*3),int(freq*1.025*3)+1)
    peak=bins[np.argmax(power[bins])]
    assert abs(peak/3/freq-1)<.025 and power[peak]>.001*power.max()
    message=[(bytes([144,midi,100]),0.)]
    unit=load_plugin(bundle)
    unit.preset_data=preset
    est=unit(message,duration=4.,sample_rate=rate,buffer_size=127).T.astype(float)
    assert est.shape==ref.shape and np.isfinite(est).all() and .0001<abs(est).max()<1
    row=[label,start/100,end/100,round(peak/3,2)]
    for clip in (ref,est):
        c=profile(clip)
        row.extend([round(float(c[0]),1),round(float(c.max()),1),round(float(c[-4:].mean()),1)])
    rows.append(row)
    if label in ('C3','C4','C5'):
        replay=load_plugin(bundle)
        replay.preset_data=preset
        assert np.array_equal(est,replay(message,duration=4.,sample_rate=rate,buffer_size=512).T)
        for clip in (ref,est):
            clip[:480]*=np.linspace(0,1,480)[:,None]
            clip[-2400:]*=np.linspace(1,0,2400)[:,None]
        pair,_=compare([ref,est])
        measured=[measure(np.rint(x*32767)/32767) for x in pair]
        assert abs(measured[0][0]-measured[1][0])<.1 and max(v[1] for v in measured)<-1
        print(label,'127/512 preset recall exact. PCM16 LUFS and dBTP',measured)
        pairs.append(pair)
with (target/'notes.csv').open('w') as f:
    w=csv.writer(f,lineterminator='\n')
    w.writerow(['note','start_s','end_s','line_near_label_hz']+
               [f'{source}_centroid_{part}_hz' for source in ('session','estimate') for part in ('first_250ms','max_250ms','last_second')])
    w.writerows(rows)
page,key=player(pairs)
page=page.replace('Bentriarch · Blind listening','Bentriarch · Filter Bloom exploratory listening').replace('Listen to A and B,','Different patches, unknown recording chain. This is an exploratory comparison. Listen to A and B,')
(target/'Bloom-ABX.html').write_text(page)
print('Local exploratory ABX PCM hash',key)
