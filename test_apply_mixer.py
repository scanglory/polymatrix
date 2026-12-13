"""Exercise measured mixer transfers on real patches from the release bundle."""
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile
import sys
import numpy as np
from pedalboard import load_plugin
from apply_mixer import apply,transplant,sha256

plugin = Path(sys.argv[1]).resolve()
bank = plugin.parent/'Factory sounds'
taps = Path('build/curve-taps/48000')


def play(path,block):
    p = load_plugin(str(plugin))
    p.load_preset(str(path.resolve()))
    midi = [(bytes([144,42,105]),.01),(bytes([128,42,0]),.56)]
    x = p(midi,duration=.75,sample_rate=48000,buffer_size=block)
    assert np.isfinite(x).all() and .0001<abs(x).max()<1,path
    return x


with TemporaryDirectory() as tmp:
    root = Path(tmp)
    out = root/'Fitted'
    fit = apply(taps,plugin,bank,out,'software',True)
    assert len(fit['sounds'])==20 and len(fit['rounded_relative_rms'])==25
    print('Software reference',fit['controls'],flush=True)
    for name,entry in fit['sounds'].items():
        assert entry['source_sha256']==sha256((bank/name).read_bytes()).hexdigest()
        assert entry['output_sha256']==sha256((out/name).read_bytes()).hexdigest()
        assert entry['source_sha256']!=entry['output_sha256']
    try:
        apply(taps,plugin,bank,out,'software')
    except FileExistsError:
        pass
    else:
        raise AssertionError('Existing folder accepted')
    for sound in ('After Hours 808','Dusk','Glass','Night Shift pluck'):
        name = sound+'.vstpreset'
        new = play(out/name,127)
        diff = np.std(new-play(bank/name,127))
        assert diff>.0001 and np.array_equal(new,play(out/name,512))
        print(sound,'RMS change',round(float(diff),6),'127/512 identical PASS',flush=True)
    p = load_plugin(str(plugin))
    p.load_preset(str(Path('build/tuning/Probe.vstpreset').resolve()))
    test = root/'Bank.vstpreset'
    test.write_bytes(p.preset_data)
    data,_ = transplant(plugin,test,fit['controls'])
    assert b'scale1="512.' in data and b'seq0="c801' in data
    p.load_preset(str(Path('build/deep/Cinder A.vstpreset').resolve()))
    test.write_bytes(p.preset_data)
    assert p.morph_mixer
    try:
        transplant(plugin,test,fit['controls'])
    except ValueError as e:
        assert 'Morph mixer' in str(e)
    else:
        raise AssertionError('Active mixer morph accepted')
    p.morph_mixer = False
    test.write_bytes(p.preset_data)
    data,_ = transplant(plugin,test,fit['controls'])
    assert b'<Comparison' in data
    print('20 reversible transfers, sequence, tuning, comparison state and morph guard PASS')
    with ZipFile('build/Bentriarch-Fitted.zip','w',ZIP_DEFLATED) as z:
        for path in sorted(out.iterdir()):
            z.write(path,'Fitted/'+path.name)
        z.write('docs/FITTED.md','Fitted/Start here.txt')
