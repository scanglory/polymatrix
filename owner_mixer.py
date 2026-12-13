"""Matched mixer listening exercise inspired by Matriarch player reports."""
import csv
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import phrase, export
from rack_compare import compare, measure, np, rate, root, wavfile

plugin=str(Path(sys.argv[1]).resolve())
folder=root/'ember-study'
folder.mkdir(exist_ok=True)
score=folder/'EmberStudy.mid'
events=phrase(score,[(key,t+i/16,end) for t,end,notes in [
    (0,5,(54,61,69,73)),(6,7.75,(61,69,73,78)),(10,14,(57,64,69,76)),
    (16,20,(50,57,64,69)),(21,23,(57,64,69,73)),(24,27,(52,59,64,71)),
    (29,31.5,(54,61,69,73))] for i,key in enumerate(notes)])

def play(p,block):
    y=p(events,duration=3.75,sample_rate=rate,buffer_size=block).T.astype(float)
    assert np.isfinite(y).all() and .0001<abs(y).max()<1
    y[-960:]*=np.linspace(1,0,960)[:,None]
    return y

def render(wave,cutoff,level):
    p=load_plugin(plugin)
    p.voice_mode,p.voice_allocation='Four notes','Reset'
    p.wave,p.detune,p.noise,p.delay=wave,0.,0.,0.
    p.mixer_curve,p.hq_drive='Asymmetric',True
    p.drive=2.
    p.cutoff,p.resonance,p.filter_amount,p.key_tracking=cutoff,.52,0.,0.
    p.attack,p.release,p.amp_sustain=6.,110.,.88
    for i in range(1,5):
        setattr(p,f'osc_{i}_level',level)
        setattr(p,f'osc_{i}_range','8 ft')
        setattr(p,f'osc_{i}_waveform','Global')
        if i>1:
            setattr(p,f'osc_{i}_tune',0.)
    y=play(p,127)
    if wave=='Saw' and cutoff==1200:
        path=folder/f'EmberStudy-{int(100*level)}.vstpreset'
        path.write_bytes(p.preset_data)
        q=load_plugin(plugin)
        q.load_preset(str(path.resolve()))
        assert np.array_equal(y,play(q,512))
    return y, float(p.cutoff), float(p.drive)

rows=[]
for wave in ('Triangle','Saw','Square','Pulse'):
    for cutoff in (18000,1200):
        takes=[]
        for level in (.2,.5,.8):
            y,hz,drive=render(wave,cutoff,level)
            takes.append(y)
            power=abs(np.fft.rfft(y,axis=0))**2
            hi=power[np.fft.rfftfreq(len(y),1/rate)>2500].sum()/power.sum()
            rows.append([wave,hz,drive,level,*measure(y),round(100*float(hi),4)])
        if wave=='Saw' and cutoff==1200:
            keys,_=compare([takes[0],takes[-1]])
        print(wave,hz,'LUFS at 20/50/80%',*[r[4] for r in rows[-3:]],flush=True)
with open('evidence/owner-mixer.csv','w') as out:
    w=csv.writer(out,lineterminator='\n')
    w.writerow(['wave','cutoff_hz','drive','level','LUFS','dBTP','above_2500Hz_power_pct'])
    w.writerows(rows)

bed=np.zeros_like(keys[0])
for name in ('Kick','Sub','Air','Clap','Hats'):
    sr,pcm=wavfile.read(root/'atlanta'/(name+'.wav'))
    assert sr==rate and pcm.dtype==np.int32
    bed+=pcm[180000:360000].astype(float)/2147483647
bed[:96]*=np.linspace(0,1,96)[:,None]
bed[-960:]*=np.linspace(1,0,960)[:,None]
with ZipFile(root/'Bentriarch-EmberStudy.zip','w',ZIP_DEFLATED) as z:
    z.write(score,score.name)
    for pct in (20,50,80):
        path=folder/f'EmberStudy-{pct}.vstpreset'
        z.write(path,path.name)
    for label,pair in [('Keys',keys),('Beat',[bed+.75*y for y in keys])]:
        name='EmberStudy-'+label
        export(folder,name,('20 percent '+label,'80 percent '+label),*compare(pair))
        wav=root/(name+'.wav')
        page=root/(name+'-ABX.html')
        sr,pcm=wavfile.read(wav)
        assert sr==rate and pcm.shape==(360000,2)
        clips=np.split(pcm.astype(float)/32767,2)
        assert player([clips])[0]==page.read_text()
        levels=[measure(x) for x in clips]
        assert abs(levels[0][0]-levels[1][0])<.1 and max(v[1] for v in levels)<-1
        print(name,'PCM16 and blind replay PASS',levels)
        for path in (wav,page):
            z.write(path,path.name)
    z.writestr('Listen.txt','''Bentriarch 0.75 | 128 BPM
The same four-note chords repeat at 3.75 s. Oscillator levels rise from 20%
to 80%. Both halves are software renders with fixed loudness compensation.
Compare the isolated keys before trying the beat. The 50% preset is included
for live playing. Load presets into a fresh instance, as each replaces the
sequence bank. Live presets retain the original gain differences.
''')
