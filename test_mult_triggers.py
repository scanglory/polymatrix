"""Run signed VST3 shared gates against independent row assignments."""
from pathlib import Path
import sys
from pedalboard import load_plugin
import numpy as np
plugin=str(Path(sys.argv[1]).resolve())
events=[(bytes([144,54,100]),0.),(bytes([128,54,0]),.26)]

def setup():
    p=load_plugin(plugin)
    p.voice_mode='Mono'
    p.aux_rate=7.
    p.route_1_input='Aux square'
    p.route_1_amount=.6
    p.cutoff,p.filter_amount,p.filter_sustain=320.,3.,.1
    p.filter_attack,p.filter_decay,p.filter_release,p.release=8.,48.,30.,32.
    return p

def play(p,sr,block=127):
    y=p(events,duration=.58,sample_rate=sr,buffer_size=block)
    assert np.isfinite(y).all() and abs(y).max()<1
    return y

for sr in (44100,48000,96000):
    plain=play(setup(),sr)
    for destinations in [('Filter',),('Amp',),('Filter','Amp')]:
        direct=setup()
        for dest in destinations:
            setattr(direct,dest.lower()+'_trigger_route','Route 1')
        expected=play(direct,sr)
        assert np.max(abs(expected-plain))>.01
        for g in (1,2):
            p=setup()
            setattr(p,f'mult_{g}_socket_1','Route 1')
            for i,dest in enumerate(destinations,2):
                setattr(p,f'mult_{g}_jack_{i}_trigger',dest+' trigger')
            q=load_plugin(plugin)
            q.raw_state=p.raw_state
            assert np.array_equal(expected,play(p,sr))
            assert np.array_equal(expected,play(q,sr,512))
            setattr(q,f'mult_{g}_socket_1','Off')
            assert np.array_equal(plain,play(q,sr,256))
    print(sr,'Hz both mults, filter/amp/both, direct routing, 127/512 recall and 256 disconnect exact PASS',flush=True)
p=setup()
p.mult_1_socket_1=p.mult_2_socket_1='Route 1'
p.mult_1_jack_2_trigger=p.mult_2_jack_2_trigger='Amp trigger'
p.route_1_amount=.2
assert not np.any(play(p,48000))
p.mult_2_socket_1='Route 2'
p.route_2_input,p.route_2_amount='Aux square',.2
assert np.max(abs(play(p,48000)))>.01
p.route_2_amount=-.2
assert not np.any(play(p,48000))
print('Duplicate source stays below gate threshold, two rows open it, inverted row cancels PASS')
