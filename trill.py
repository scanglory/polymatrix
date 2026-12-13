"""Audible held-chord restoration test for manual section 4.5."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
from pedalboard import load_plugin
from phrase_compare import phrase, export
from rack_compare import compare, measure, np, rate, root, wavfile

# Stagger the lower triad so note order is unambiguous. The first bar
# exceeds capacity by one, the second by two. Units are sixteenths.
CHORD = (54,57,61)
NOTES = [(key,i/4,31) for i,key in enumerate(CHORD)] + [
    (73,3,5.5),(76,4,6.5),(73,6,8.5),(76,8,10.5),(73,10,12),
    (69,16,20),(73,17,21),(76,18,22),(73,25,26.5),(69,27,29)]
WINDOWS = (1,4.25,13,18.5,23,29.5)
EXPECTED = ('111','011','011','001','001','001'), ('111','011','111','001','111','111')


def levels(audio,sr):
    # Measure fundamentals independently in both channels before summing power.
    t = np.arange(round(.095*sr))/sr
    freq = 440*2**((np.array(CHORD)-69)/12)
    basis = np.exp(-2j*np.pi*freq[:,None]*t)*np.hanning(len(t))
    result = []
    for step in WINDOWS:
        start = round(step*60/128/4*sr)
        result.append(np.linalg.norm(np.einsum('ft,tc->fc',basis,audio[start:start+len(t)]),axis=1))
    return 20*np.log10(np.maximum(result,1e-12)/np.maximum(result[0],1e-12))


def main(bundle):
    dest = root/'trill'
    dest.mkdir(exist_ok=True)
    score = dest/'Trill.mid'
    events = phrase(score,NOTES)
    assets = [score]
    parts,states = [],[]
    for i,policy in enumerate(('Reset','Reset + recall')):
        p = load_plugin(str(bundle))
        p.load_preset(str(bundle.parent/'Factory sounds/Dusk.vstpreset'))
        p.voice_allocation = policy
        p.attack,p.release,p.detune = 24.,110.,3.
        p.osc_2_level = 1.
        p.osc_2_waveform = 'Global'
        p.cutoff = 2200.
        path = dest/f'Trill {policy}.vstpreset'
        path.write_bytes(p.preset_data)
        assets.append(path)
        q = load_plugin(str(bundle))
        q.load_preset(str(path.resolve()))
        assert q.voice_mode=='Four notes' and q.voice_allocation==policy
        states.append({k:v.raw_value for k,v in q.parameters.items()})
        for sr in (44100,96000,48000):
            a,b = [unit(events,duration=3.75,sample_rate=sr,buffer_size=block).T
                   for unit,block in ((p,127),(q,512))]
            assert np.array_equal(a,b) and np.isfinite(a).all() and abs(a).max()<1
            db = levels(a,sr)
            assert np.isfinite(db).all() and np.all((abs(db)<3)|(db<-25))
            print(policy,sr,"127/512 identical, chord dB",db.round(1).tolist(),flush=True)
            mask = tuple(''.join('1' if x>-18 else '0' for x in row) for row in db)
            assert mask==EXPECTED[i],mask
        x = a.astype(float)
        x[-960:] *= np.linspace(1,0,960)[:,None]
        parts.append(x)
    assert {k for k,v in states[0].items() if abs(v-states[1][k])>1e-6}=={'voice_allocation'}
    first = round(5.5*5625)
    assert np.array_equal(parts[0][:first],parts[1][:first])
    bed = np.zeros_like(parts[0])
    for name in ('Sub','Air','Kick','Clap','Hats'):
        sr,pcm = wavfile.read(root/'atlanta'/f'{name}.wav')
        assert sr==rate and pcm.dtype==np.int32
        bed += pcm[180000:360000].astype(float)/2147483647
    bed[:96] *= np.linspace(0,1,96)[:,None]
    bed[-960:] *= np.linspace(1,0,960)[:,None]
    gain = .42/max(abs(x).max() for x in parts)
    for tag,pair in [('Keys',parts),('Beat',[bed+gain*x for x in parts])]:
        name = 'Trill-'+tag
        export(dest,name,('Reset '+tag,'Recall '+tag),*compare(pair))
        audio = root/(name+'.wav')
        sr,pcm = wavfile.read(audio)
        assert sr==rate and pcm.shape==(360000,2)
        metrics = [measure(x) for x in np.split(pcm.astype(float)/32767,2)]
        assert abs(metrics[0][0]-metrics[1][0])<.1 and max(v[1] for v in metrics)<-1
        print(tag,'matched PCM',metrics,'PASS')
        assets.extend((audio,root/(name+'-ABX.html')))
    archive = root/'Bentriarch-Trill.zip'
    temp = dest/'Trill.tmp'
    with ZipFile(temp,'w',ZIP_DEFLATED) as z:
        for path in assets:
            z.write(path,path.name)
        z.write('docs/TRILL.md','Start here.txt')
    with ZipFile(temp) as z:
        assert z.testzip() is None and len(z.namelist())==8
    temp.replace(archive)


if __name__=='__main__':
    main(Path(sys.argv[1]).resolve())
