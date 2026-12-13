"""Compare mult and direct timing routes in the hosted VST3."""
from pathlib import Path
import sys
from pedalboard import load_plugin
import numpy as np

bundle=str(Path(sys.argv[1]).resolve())
keys=[(bytes([144,n,96]),.05+i*.01) for i,n in enumerate((57,64,69))]
fields={'Arp clock':'step_clock_utility','Arp reset':'step_reset_utility',
        'Arp run':'run_gate_utility','Delay sync':'delay_sync_utility','LFO sync':'lfo_sync_utility'}

def setup(case):
    p=load_plugin(bundle)
    p.voice_mode,p.wave,p.detune,p.amp_sustain='Mono','Triangle',0.,1.
    p.release,p.delay,p.feedback,p.noise=10.,0.,0.,0.
    p.route_1_input,p.route_1_amount,p.aux_rate='Aux square',1.,4.
    p.route_2_input,p.route_2_amount='DC',1.
    p.arp_rate,p.division,p.arp_gate=4.,'Free',90.
    p.arpeggiator=case not in ('Arp run','LFO sync','Delay sync')
    p.step_clock='External L'
    if case in ('Arp run','Arp reset'):
        p.step_clock_utility='Route 1'
    if case in ('LFO sync','Shared'):
        p.main_rate=.07
        p.route_3_input,p.route_3_destination,p.route_3_amount='Main LFO','Pitch 1',.25
    if case in ('Delay sync','Shared'):
        p.independent_delay_tap,p.delay_tempo=True,150.
        p.clock,p.left_division,p.delay_spacing='1/4','1/8',0.
        p.delay,p.delay_circuit,p.delay_motion=.65,'Bright',0.
    return p

def play(p,sr,block=127):
    y=p(keys,duration=1.19,sample_rate=sr,buffer_size=block)
    assert np.isfinite(y).all() and abs(y).max()<1
    return y

for sr in (44100,48000,96000):
    for case in [*fields,'Shared']:
        src='Route 2' if case in ('Arp run','Arp reset') else 'Route 1'
        dest=['Arp clock','LFO sync','Delay sync'] if case=='Shared' else [case]
        plain=play(setup(case),sr)
        direct=setup(case)
        for name in dest:
            setattr(direct,fields[name],src)
        expected=play(direct,sr)
        assert abs(expected-plain).max()>.001,case
        for g in (1,2):
            p=setup(case)
            setattr(p,f'mult_{g}_socket_1',src)
            for i,name in enumerate(dest,2):
                setattr(p,f'mult_{g}_jack_{i}_timing',name)
            q=load_plugin(bundle)
            q.preset_data=p.preset_data
            assert np.array_equal(expected,play(p,sr)),(case,g)
            assert np.array_equal(expected,play(q,sr,512)),(case,g,'recall')
            setattr(q,f'mult_{g}_socket_1','Off')
            assert np.array_equal(plain,play(q,sr,256)),(case,g,'disconnect')
        print(sr,case,'both mults, direct, 127/512 recall and 256 disconnect exact PASS',flush=True)
