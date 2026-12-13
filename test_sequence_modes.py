"""Exercise pattern changes while the VST3 continues processing live audio."""
from pathlib import Path
import sys
from pedalboard import load_plugin
import numpy as np

plugin = str(Path(sys.argv[1]).resolve())
seed = str(Path("build/independent/Trace.vstpreset").resolve())

def instrument(**params):
    p = load_plugin(plugin)
    p.load_preset(seed)
    assert not (p.resume_sequence or p.queue_sequence_changes or p.avoid_random_repeats)
    for key, value in params.items():
        setattr(p, key, value)
    raw = p.raw_state
    p = load_plugin(plugin)
    p.raw_state = raw
    for key,value in params.items():
        assert getattr(p,key) == value, (key,value)
    return p

def expect(audio,at,note):
    a=audio[round(sr*at):round(sr*(at+.1))]
    assert np.isfinite(a).all()
    if note is None:
        assert np.std(a)<.0001, (at,np.std(a))
        return
    spec = abs(np.fft.rfft(a*np.hanning(len(a)),sr))
    hz = 440*2**((note-69)/12)
    assert abs(np.argmax(spec)-hz)<3 and spec.max()>.002*len(a), (sr,at,note,np.argmax(spec))

for sr in (44100,48000,96000):
    for resume in (False,True):
        p=instrument(resume_sequence=resume,sequence_keyboard="First note")
        events=[(bytes(msg),at) for at,msg in [
            (.01,[144,48,100]),(.17,[128,48,0]),(.4,[144,60,100]),(.6,[128,60,0])]]
        y=p(events,duration=.85,sample_rate=sr,buffer_size=127)[0]
        expect(y,.05,48)
        expect(y,.24,None)
        expect(y,.44,67 if resume else 60)
        expect(y,.69,None)
    for queue in (False,True):
        for block in (127,512):
            p=instrument(queue_sequence_changes=queue)
            first=p([],duration=.4,sample_rate=sr,buffer_size=block)[0]
            p.pattern="Sequence 2"
            second=p([],duration=1.,sample_rate=sr,buffer_size=block,reset=False)[0]
            y=np.concatenate((first,second))
            expect(y,.04,48)
            expect(y,.27,55)
            for at,delayed,immediate in [(.52,None,72),(.79,60,69),(1.04,72,67)]:
                expect(y,at,delayed if queue else immediate)
    for avoid in (False,True):
        p=instrument(pattern="Sequence 3",direction="Random",avoid_random_repeats=avoid)
        y=p([],duration=3.,sample_rate=sr,buffer_size=127)[0]
        notes=[]
        for i in range(12):
            start=round(sr*(i*.25+.04))
            a=y[start:start+sr//10]
            hz=np.argmax(abs(np.fft.rfft(a*np.hanning(len(a)),sr)))
            assert min(abs(hz-131),abs(hz-262))<=3
            notes.append(hz>190)
        assert bool(np.all(np.diff(notes)))==avoid,notes
    print(sr,"Hz restart/resume, queue timing 127/512, random repeated pitch, VST3 recall PASS",flush=True)
