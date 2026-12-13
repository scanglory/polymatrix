"""Export a fresh VST3 starting patch and a matched Atlanta performance."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
from pedalboard import load_plugin
from anchor_beat import mix_bass
from blind_test import player
from phrase_compare import export, phrase
from rack_compare import compare, measure, np, rate, root, wavfile

# Matriarch manual pp. 62–70. Leave external MIDI and transport opt-in.
CHANGES = {
    "glide_type": ("Fixed time","Fixed rate"),
    "gated_glide": (False,True),
    "tune_span": (12.,7.),
    "delay_circuit": ("Classic","Bright"),
    "delay_time_cv": ("CV ms","CV steps"),
    "clock_input_pulses": ("One step","4 PPQN"),
    "sequence_keyboard": ("Middle C","First note"),
    "lock_keys_to_grid": (False,True),
    "velocity_curve": ("Linear","Base"),
}
PRESERVE = dict(mono_priority="Last note", pitch_bend_range="2 st", pitch_variance=0.,
                unipolar_square=False, noise_high_pass=0., pattern_cv_only=False,
                receive_program_changes=True, send_program_changes=False, always_send_clock=False,
                resume_sequence=False, repeat_ends=True, queue_sequence_changes=False,
                swing=50., clock_output_pulses="4 PPQN", voice_allocation="Reset",
                paraphonic_unison="Use Flow allocation", tuning_table="0  Equal temperament",
                avoid_random_repeats=False, cv_mirroring="Separate", midi_input_channel="All",
                send_keys=False, send_arp_seq=False, send_wheels=False, panel_cc_output="Send off",
                midi_clock_input="MIDI in - Off", midi_clock_output="MIDI out - Off")


def apply(p):
    for key,(_,target) in CHANGES.items():
        setattr(p,key,target)


def make(bundle):
    dest = root/"playing"
    dest.mkdir(exist_ok=True)
    p = load_plugin(str(bundle))
    before = {k:v.raw_value for k,v in p.parameters.items()}
    for k,(old,_) in CHANGES.items():
        assert getattr(p,k)==old,k
    apply(p)
    starter = dest/"Playing defaults.vstpreset"
    starter.write_bytes(p.preset_data)
    q = load_plugin(str(bundle))
    q.load_preset(str(starter.resolve()))
    for k,expected in {**PRESERVE, **{k:v[1] for k,v in CHANGES.items()}}.items():
        assert getattr(q,k)==expected,(k,getattr(q,k))
    changed = {k for k,v in q.parameters.items() if abs(v.raw_value-before[k])>1.e-6}
    assert changed == set(CHANGES),changed.symmetric_difference(CHANGES)
    print(len(before),"host parameters checked, nine changes and MIDI opt-ins preserved PASS",flush=True)
    # Overlaps of different sizes reveal the contrast between time and rate.
    score = dest/"Strata.mid"
    midi = phrase(score,[(30,0,4.25),(33,4,6.25),(42,6,7.75),(30,10,12.25),
                         (37,12,13.25),(30,13,15.5),(30,16,18.5),(35,18,20.25),
                         (33,20,21.5),(30,22,24.5),(42,24,26.25),(31,26,28.25),
                         (30,28,31.75)])
    parts = []
    assets = [starter,score]
    for variant in ("Time","Rate"):
        p = load_plugin(str(bundle))
        p.load_preset(str(bundle.parent/"Factory sounds"/"After Hours 808.vstpreset"))
        p.glide = 240.
        p.legato_glide = True
        if variant=="Rate":
            apply(p)
        path = dest/f"Strata {variant}.vstpreset"
        path.write_bytes(p.preset_data)
        assets.append(path)
        q = load_plugin(str(bundle))
        q.load_preset(str(path.resolve()))
        assert q.glide_type == ("Fixed rate" if variant=="Rate" else "Fixed time")
        a,b = [unit(midi,duration=3.75,sample_rate=rate,buffer_size=size).T
               for unit,size in ((p,127),(q,512))]
        assert np.array_equal(a,b) and np.isfinite(a).all() and .001<abs(a).max()<1
        x = a.astype(float)
        x[:96] *= np.linspace(0,1,96)[:,None]
        x[-960:] *= np.linspace(1,0,960)[:,None]
        parts.append(x)
    assert np.std(parts[0]-parts[1])>.001
    for tag,mix in (("808",compare),("Beat",mix_bass)):
        name = "Strata-"+tag
        export(dest,name,("Time "+tag,"Rate "+tag),*mix(parts))
        audio = root/(name+".wav")
        page = root/(name+"-ABX.html")
        sr,pcm = wavfile.read(audio)
        assert sr==rate and pcm.shape==(360000,2)
        clips = np.split(pcm.astype(float)/32767.,2)
        assert player([clips])[0]==page.read_text()
        values = [measure(c) for c in clips]
        assert abs(values[0][0]-values[1][0])<.1 and max(v[1] for v in values)<-1
        print(tag,"matched PCM, blind player and 127/512 preset replay PASS",values)
        assets.extend((audio,page))
    with ZipFile(root/"Bentriarch-Strata.zip","w",ZIP_DEFLATED) as z:
        for path in assets:
            z.write(path,path.name)
        z.writestr("Start here.txt",Path("docs/PLAYING-DEFAULTS.md").read_text().split("## Verification")[0])


if __name__=="__main__":
    make(Path(sys.argv[1]).resolve())
