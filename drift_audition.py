"""Level-matched Atlanta chord replay for repeating and organic drift."""
import mido
import sys
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import export
from rack_compare import compare, measure, np, rate, root, wavfile

folder=root/'drift'
folder.mkdir(exist_ok=True)
events=[]
at=0.
for msg in mido.MidiFile(root/'atlanta'/'Dusk.mid'):
    at+=msg.time
    frame=round(at*rate)-180000
    if 0<=frame<180000 and msg.type in ('note_on','note_off'):
        events.append((bytes(msg.bytes()),(frame+.25)/rate))
assert events and events[0][1]<1/rate
def render(mode):
    unit=load_plugin(sys.argv[1])
    unit.preset_data=(root/'atlanta'/'Dusk.vstpreset').read_bytes()
    unit.detune=0.
    unit.oscillator_drift=6.
    unit.organic_drift=mode
    return unit(events,duration=3.75,sample_rate=rate,buffer_size=127).T
keys=np.array([render(False),render(True)],dtype=float)
assert not np.array_equal(keys[0],keys[1])
assert np.isfinite(keys).all() and np.max(np.abs(keys))<1
keys[:,-960:]*=np.linspace(1,0,960)[:,None]
print(len(events),'Dusk note events, 6 cents drift')
print('Unmatched LUFS and true peak',*[measure(y) for y in keys])
pair,metrics=compare(keys)
bed=np.zeros_like(keys[0])
for name in ('Kick','Sub','Air','Clap','Hats'):
    sr,pcm=wavfile.read(root/'atlanta'/(name+'.wav'))
    assert sr==rate and pcm.dtype==np.int32
    bed+=pcm[180000:360000].astype(float)/2147483647
bed[:96]*=np.linspace(0,1,96)[:,None]
bed[-960:]*=np.linspace(1,0,960)[:,None]
for name,clips,levels in [('Keys',pair,metrics),('Beat',*compare([bed+.68*y for y in pair]))]:
    title='Drift-'+name
    export(folder,title,('Repeating '+name,'Organic '+name),clips,levels)
    sr,pcm=wavfile.read(root/(title+'.wav'))
    assert sr==rate and pcm.shape==(360000,2)
    halves=np.split(pcm.astype(float)/32767,2)
    assert player([halves])[0]==(root/(title+'-ABX.html')).read_text()
    loud=[measure(y) for y in halves]
    assert abs(loud[0][0]-loud[1][0])<.1 and max(v[1] for v in loud)<-1
    print(name,'PCM and blind player PASS',loud)
