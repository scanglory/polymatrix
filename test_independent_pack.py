"""Read only the delivered performance pack, render with the VST3 and verify the comparisons."""
import base64
import hashlib
import io
import json
from pathlib import Path
import sys
from zipfile import ZipFile
from tempfile import TemporaryDirectory

import mido
from pedalboard import load_plugin
from rack_compare import measure, np, rate, root, wavfile

plugin = str(Path(sys.argv[1]).resolve())


def match(signal,reference,limit):
    gain = np.sum(signal*reference)/np.sum(signal**2)
    error = np.max(abs(signal*gain-reference))
    assert gain>0 and error<limit, (gain,error)
    return error


def read(path):
    hz,x = wavfile.read(path)
    assert hz == rate and x.ndim==2 and x.shape[1]==2
    return x.astype(float) if x.dtype.kind=="f" else x.astype(float)/32768


with TemporaryDirectory() as temp, ZipFile(root/"Bentriarch-Independent.zip") as z:
    assert z.testzip() is None and len(z.namelist())==18
    folder = Path(temp)
    z.extractall(folder)
    stems = {f.stem[5:]:read(f) for f in folder.glob("Stem *.wav")}
    for patch,labels in [("Underpass",("Sequence","Sequence with lead")),
                         ("Afterglow",("Chords","Chords with CV"))]:
        events,t = [],0.
        for event in mido.MidiFile(folder/(patch+".mid")):
            t += event.time
            if not event.is_meta:
                events.append((bytes(event.bytes()),t))
        assert len(events)>0 and .5<t<3.75
        for i,label in enumerate(labels):
            p = load_plugin(plugin)
            p.load_preset(str(folder/(patch+".vstpreset")))
            if patch=="Afterglow" and not i:
                p.arpeggiator=False
            keys = [] if patch=="Underpass" and not i else events
            x = p(keys,duration=3.75,sample_rate=rate,buffer_size=256).T.astype(float)
            x[:96] *= np.linspace(0,1,96)[:,None]
            x[-960:] *= np.linspace(1,0,960)[:,None]
            if patch=="Underpass":
                for index in (0,10,13,16,22,28):
                    start = index*5625
                    x[start:start+16000] *= (1-.83*np.exp(-23*np.arange(16000)/rate))[:,None]
            print(label,"maximum error after gain",match(x,stems[label],1.e-6))
    beat = stems["Drums and bells"]
    bass,lead = stems["Sequence"],stems["Sequence with lead"]
    pad,cv = stems["Chords"],stems["Chords with CV"]
    for tag,pair in (("Keys",(bass,lead)),("CV",(pad,cv)),
                     ("Beat",(beat+bass+cv,beat+lead+cv)),
                     ("Motion",(beat+lead+pad,beat+lead+cv))):
        name = "Independent-"+tag
        ab = read(folder/(name+".wav"))
        html = (folder/(name+"-ABX.html")).read_text()
        line = next(line for line in html.splitlines() if line.startswith("const encoded="))
        row, = json.loads(line.removeprefix("const encoded=").removesuffix(";"))
        raw = [base64.b64decode(s,validate=True) for s in row]
        assert hashlib.sha256(b"".join(raw)).hexdigest() in html
        left,right = [read(io.BytesIO(blob)) for blob in raw]
        assert np.array_equal(np.concatenate([left,right]),ab)
        errors = [match(signal,pcm,2.e-5) for signal,pcm in zip(pair,(left,right))]
        (a,p1),(b,p2) = map(measure,(left,right))
        assert abs(a-b)<.1 and max(p1,p2)<-1
        print(tag, "PCM16 matches ABX, reconstruction peak error",max(errors),
              "loudness difference",round(abs(a-b),2),"LU")
