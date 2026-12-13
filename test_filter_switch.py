"""Measure the first changed sample when both filter jacks drive VCAs."""
from pathlib import Path
import sys
import numpy as np
from pedalboard import load_plugin


def check(path):
    p = load_plugin(str(path.resolve()))
    p.vca_1_input,p.vca_2_input = 'VCF 1','VCF 2'
    p.cutoff,p.resonance,p.spacing,p.delay = 740.,.45,-.55,0.
    modes = p.parameters['filter_mode'].valid_values
    worst = 0
    for sr,block in ((44100,64),(48000,127),(96000,512)):
        for cable in ('Normal','VCF 1'):
            p.vcf_2_input = cable
            def run(change):
                p.filter_mode = modes[2]
                p([(bytes([144,52,100]),0.)],duration=.073,sample_rate=sr,buffer_size=block)
                if change:
                    p.filter_mode = modes[0]
                return p([],duration=.03,sample_rate=sr,buffer_size=block,reset=False)
            delta = abs(run(True)-run(False))
            assert np.isfinite(delta).all() and delta[:,int(.01*sr):].max()>.001
            worst = max(worst,float(delta[:,0].max()))
    print(path.parent.name,'first sample max difference',worst,flush=True)
    return worst


if __name__=='__main__':
    if len(sys.argv)>2:
        assert check(Path(sys.argv[2]))>.001
    assert check(Path(sys.argv[1]))<1.e-6
