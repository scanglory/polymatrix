"""Fit simultaneous taps and apply only the mixer controls to copies of VST3 sounds."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory

from pedalboard import load_plugin
from mixer_profile import build


def transplant(plugin, source, controls):
    original = source.read_bytes()
    p = load_plugin(str(plugin.resolve()))
    # Accept only patches that round trip exactly with this instrument.
    # This catches foreign plug-ins and implicit state migrations.
    if original[:4]!=b'VST3' or original[8:40]!=p.preset_data[8:40]:
        raise ValueError(f"{source.name} is not a Bentriarch preset")
    p.preset_data = original
    if p.preset_data != original:
        raise ValueError(f"Save {source.name} again using this version before fitting")
    if p.morph_mixer and b'<Comparison' in original:
        raise ValueError(f"Disable Morph mixer in a copy of {source.name} before fitting")
    changes = dict(controls,mixer_curve="Asymmetric")
    before = {k:p.parameters[k].raw_value for k in changes}
    for k,value in changes.items():
        setattr(p,k,value)
    result = p.preset_data
    q = load_plugin(str(plugin.resolve()))
    q.preset_data = result
    if q.mixer_curve!="Asymmetric" or any(abs(getattr(q,k)-v)>.0001 for k,v in controls.items()):
        raise ValueError(f"Mixer recall failed on {source.name}")
    # Reverse the five edits on a fresh instance and compare the entire
    # serialized state, including tunings, sequence slots and comparison data.
    for k,value in before.items():
        q.parameters[k].raw_value = value
    if q.preset_data != original:
        raise ValueError(f"Unable to verify unchanged state for {source.name}")
    return result,dict(source_sha256=sha256(original).hexdigest(),
                       output_sha256=sha256(result).hexdigest())


def apply(folder,plugin,source,out,origin,stacks=False):
    if out.exists():
        raise FileExistsError(out)
    sounds = sorted(source.glob('*.vstpreset')) if source.is_dir() else [source]
    if not sounds or any(not s.is_file() or s.suffix.lower()!='.vstpreset' for s in sounds):
        raise ValueError("Select a VST3 preset or a folder containing VST3 presets")
    with TemporaryDirectory() as tmp:
        fitted = build(folder,plugin,Path(tmp)/'fit',origin,stacks)
    copies = {}
    fitted["sounds"] = {}
    for s in sounds:
        copies[s.name],fitted["sounds"][s.name] = transplant(plugin,s,fitted["controls"])
    payload = json.dumps(fitted,indent=2,allow_nan=False)
    out.mkdir(parents=True,exist_ok=False)
    for name,data in copies.items():
        (out/name).write_bytes(data)
    (out/'Applied mixer.json').write_text(payload+'\n')
    return fitted


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('folder','plugin','source','out'):
        parser.add_argument(arg,type=Path)
    parser.add_argument('--origin',required=True,choices=('software','hardware'))
    parser.add_argument('--stacks',action='store_true',help='Require all six Trio and Quartet checks')
    report = apply(**vars(parser.parse_args()))
    print(len(report['sounds']),'verified copies',report['controls'])
