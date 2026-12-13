"""Audible held-chord restoration test for manual section 4.5."""
from pathlib import Path
import sys
import mido
import subprocess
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


def fundamentals(audio,sr,keys):
    # Measure fundamentals independently in both channels before summing power.
    t = np.arange(round(.095*sr))/sr
    freq = 440*2**((np.array(keys)-69)/12)
    basis = np.exp(-2j*np.pi*freq[:,None]*t)*np.hanning(len(t))
    result = []
    for step in WINDOWS:
        start = round(step*60/128/4*sr)
        result.append(np.linalg.norm(np.einsum('ft,tc->fc',basis,audio[start:start+len(t)]),axis=1))
    return np.maximum(result,1e-12)


def levels(audio,sr):
    result=fundamentals(audio,sr,CHORD)
    return 20*np.log10(result/result[0])


def add_switches(score):
    mid=mido.MidiFile(score)
    track=mid.add_track()
    last=0
    for step,value in ((2.5,64),(15,0),(22.5,127)):
        at=round(step*120)
        track.append(mido.Message("control_change",control=94,value=value,time=at-last))
        last=at
    mid.save(score)
    events=[]
    t=0.
    for msg in mido.MidiFile(score):
        t+=msg.time
        if not msg.is_meta:
            events.append((bytes(msg.bytes()),t))
    return events


def main(bundle,bank,switch):
    title="Turnaround" if switch else "Trill"
    dest = root/title.lower()
    dest.mkdir(exist_ok=True)
    score = dest/(title+'.mid')
    # Keep upper test notes clear of the low chord's octave and third harmonics.
    notes=[({69:68,73:71,76:74}.get(k,k),a,b) for k,a,b in NOTES] if switch else NOTES
    events = phrase(score,notes)
    if switch:
        events=add_switches(score)
    assets = [score]
    parts,states = [],[]
    names=("Fixed","Moving") if switch else ("Reset","Reset + recall")
    for i,policy in enumerate(names):
        p = load_plugin(str(bundle))
        p.load_preset(str(bank/'Dusk.vstpreset'))
        p.voice_allocation = "Reset + recall" if switch else policy
        if switch:
            p.panel_cc_input = "Read 7 bit" if i else "Read off"
        p.attack,p.release,p.detune = 24.,110.,3.
        if switch:
            p.detune=1.
        p.osc_2_level = 1.
        p.osc_2_waveform = 'Global'
        p.cutoff = 2200.
        path = dest/f'{title} {policy}.vstpreset'
        path.write_bytes(p.preset_data)
        assets.append(path)
        q = load_plugin(str(bundle))
        q.load_preset(str(path.resolve()))
        assert q.voice_mode=='Four notes' and q.voice_allocation==p.voice_allocation
        states.append({k:v.raw_value for k,v in q.parameters.items()})
    if switch:
        subprocess.run([root/"PluginCheck_artefacts/Release/PluginCheck",bundle,"voice-switch"],check=True)
    for i,policy in enumerate(names):
        for sr in (44100,96000,48000):
            if switch:
                a,b=[np.fromfile(dest/f"{policy}{sr}-{block}.f32",dtype="<f4").reshape(-1,2)
                     for block in (127,512)]
                assert a.shape==(int(3.75*sr),2)
            else:
                def play(block):
                    unit=load_plugin(str(bundle))
                    unit.load_preset(str((dest/f"{title} {policy}.vstpreset").resolve()))
                    return unit(events,duration=3.75,sample_rate=sr,buffer_size=block).T
                a,b=play(127),play(512)
            assert np.array_equal(a,b) and np.isfinite(a).all() and abs(a).max()<1
            db = levels(a,sr)
            assert np.isfinite(db).all()
            if switch and i:
                # Duo sums two detuned oscillators per pitch. Their phase can
                # reinforce or cancel, so check spectral peaks within each chord.
                mag=fundamentals(a,sr,CHORD+(68,71,74))
                rel=20*np.log10(mag/mag.max(axis=1,keepdims=True))
                for row,present in enumerate(("111000","000011","011000","000001","111000","111000")):
                    for value,flag in zip(rel[row],present):
                        assert value > -18 if flag=="1" else value < -25,(sr,row,rel[row])
                assert (abs(db[[0,4,5]])<3).all()
            else:
                assert np.all((abs(db)<3)|(db<-25))
            print(policy,sr,"127/512 identical, chord dB",db.round(1).tolist(),flush=True)
            mask = tuple(''.join('1' if x>-18 else '0' for x in row) for row in db)
            expected=(EXPECTED[1],("111","000","011","000","111","111")) if switch else EXPECTED
            assert mask==expected[i],mask
        x = a.astype(float)
        x[-960:] *= np.linspace(1,0,960)[:,None]
        parts.append(x)
    assert {k for k,v in states[0].items() if abs(v-states[1][k])>1e-6}=={'panel_cc_input' if switch else 'voice_allocation'}
    first = int((2.5 if switch else 5.5)*5625)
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
        name = title+'-'+tag
        export(dest,name,(("Fixed " if switch else "Reset ")+tag,("Moving " if switch else "Recall ")+tag),*compare(pair))
        audio = root/(name+'.wav')
        sr,pcm = wavfile.read(audio)
        assert sr==rate and pcm.shape==(360000,2)
        metrics = [measure(x) for x in np.split(pcm.astype(float)/32767,2)]
        assert abs(metrics[0][0]-metrics[1][0])<.1 and max(v[1] for v in metrics)<-1
        print(tag,'matched PCM',metrics,'PASS')
        assets.extend((audio,root/(name+'-ABX.html')))
    archive = root/('Bentriarch-'+title+'.zip')
    temp = dest/(title+'.tmp')
    with ZipFile(temp,'w',ZIP_DEFLATED) as z:
        for path in assets:
            z.write(path,path.name)
        z.write('docs/VOICE-SWITCH.md' if switch else 'docs/TRILL.md','Start here.txt')
    with ZipFile(temp) as z:
        assert z.testzip() is None and len(z.namelist())==8
    temp.replace(archive)


if __name__=='__main__':
    switch="--switch" in sys.argv
    if switch:
        sys.argv.remove("--switch")
    bundle=Path(sys.argv[1]).resolve()
    main(bundle,Path(sys.argv[2]) if len(sys.argv)>2 else bundle.parent/"Factory sounds",switch)
