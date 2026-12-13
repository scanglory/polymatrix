"""One oscillator per pitch versus updating paired unison on a rolling chord."""
from pathlib import Path
import sys
from pedalboard import load_plugin
from phrase_compare import phrase, export
from rack_compare import compare, np, rate, root, wavfile


def render(plugin, *, verbose=True):
    results = []
    dest = root/"voicing"
    dest.mkdir(exist_ok=True)
    # The low key stays held as the upper notes enter and lift in reverse order.
    notes = [(key, bar+start, bar+stop)
             for bar, chord in ((0,(54,61,66,69)),(16,(54,61,67,69)))
             for key,start,stop in zip(chord,(0,3,5,7),(15.5,12,11,9))]
    midi = phrase(dest/"Voicing.mid",notes)
    pads = []
    labels = ("Reset", "Paired + update")
    for mode in ("Use Flow allocation",labels[1]):
        p = load_plugin(str(plugin))
        p.load_preset(str(plugin.parent/"Factory sounds"/"Dusk detuned.vstpreset"))
        assert p.voice_mode == "Four notes" and not p.arpeggiator
        p.voice_allocation, p.paraphonic_unison = "Reset", mode
        x = p(midi,duration=3.75,sample_rate=rate,buffer_size=127).T
        assert np.isfinite(x).all() and .01 < np.max(abs(x)) < 1.
        pads.append(x)
    assert np.std(pads[0]-pads[1]) > .005
    bed = np.zeros_like(pads[0], dtype=float)
    for stem in ("Sub","Bell","Air","Kick","Clap","Hats"):
        sr,pcm = wavfile.read(root/"atlanta"/f"{stem}.wav")
        assert sr == rate and pcm.dtype == np.int32 and pcm.shape == (1440000,2)
        bed += pcm[180000:360000].astype(float)/2147483647
    gain = .39/max(np.max(abs(x)) for x in pads)
    for tag,clips in (("Beat",[bed+gain*x for x in pads]),("Solo",pads)):
        for clip in clips:
            clip[:96] *= np.linspace(0,1,96)[:,None]
            clip[-960:] *= np.linspace(1,0,960)[:,None]
        pair, metrics = compare(clips)
        key = export(dest,"Voicing-"+tag,[tag+" "+label for label in labels],pair,metrics,
                     verbose=verbose)
        results.append((tag,key,metrics))
    return results


if __name__ == "__main__":
    render(Path(sys.argv[1]).resolve())
