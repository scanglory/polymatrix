"""Parallel envelope and oscillator routing on an Atlanta bell line."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED
from pedalboard import load_plugin
from blind_test import player
from phrase_compare import export, phrase
from rack_compare import compare, measure, np, rate, root, wavfile

gate = "--gate" in sys.argv
if gate:
    sys.argv.remove("--gate")
osc = "--osc" in sys.argv
timing = "--timing" in sys.argv
if timing:
    sys.argv.remove("--timing")
if sum((gate,osc,timing))>1:
    raise ValueError("Choose one mult demo")
if osc:
    sys.argv.remove("--osc")
title="Pendulum" if timing else "Relay" if gate else "Filament" if osc else "Prism"
plugin = str(Path(sys.argv[1]).resolve())
folder = Path(sys.argv[2]) if len(sys.argv)>2 else Path(plugin).parent/"Factory sounds"
dest = root/title.lower()
dest.mkdir(exist_ok=True)
original = folder/"Glass.vstpreset"
patched = dest/(title+".vstpreset")
score = dest/(title+".mid")
midi = phrase(score, [(66,0,3),(73,4,5),(81,6,9),(78,10,12),(69,13,15),
                      (66,16,19),(73,20,21),(81,22,25),(76,26,27),(73,28,31)])

def render(p, block):
    y = p(midi,duration=3.75,sample_rate=rate,buffer_size=block).T.astype(float)
    assert np.isfinite(y).all() and .001<np.max(abs(y))<1
    y[-960:] *= np.linspace(1,0,960)[:,None]
    return y

p = load_plugin(plugin)
p.load_preset(str(original))
sockets=[f"mult_{i}_socket_{j}" for i in (1,2) for j in range(1,5)]
if timing:
    p.parameters["aux_rate"].raw_value=((128/30-.07)/(520-.07))**.2
    p.main_rate=2.75
    p.clock,p.left_division,p.delay_spacing="1/4","1/8",0.
    p.delay,p.feedback=.39,.38
    p.route_1_input,p.route_1_amount="Aux square",1.
    p.route_2_input,p.route_2_amount="Main LFO",.55
    sockets=[sockets[0],"mult_1_jack_2_timing","mult_1_jack_3_timing",sockets[3],*sockets[4:]]
    values=["Route 1","Delay sync","LFO sync","Off","Route 2","CV Cutoff 1","CV Cutoff 2","Off"]
elif gate:
    # Eighth-note main LFO and sixteenth-note auxiliary square at 128 BPM.
    p.parameters["aux_rate"].raw_value=((128/15-.07)/(520-.07))**.2
    p.main_rate=128/30
    p.filter_amount,p.filter_attack,p.filter_decay=3.2,8.,65.
    p.filter_release,p.release=35.,55.
    p.route_1_input,p.route_1_control,p.route_1_amount="Key gate","Aux square",0.
    p.route_2_input,p.route_2_amount="Main LFO",.48
    sockets=[sockets[0],"mult_1_jack_2_trigger","mult_1_jack_3_trigger",sockets[3],
             sockets[4],"mult_2_jack_2_trigger",sockets[6],sockets[7]]
    values=["Route 1","Filter trigger","Amp trigger","Off","Route 2","Filter trigger","CV Cutoff 1","Off"]
elif osc:
    p.osc_1_waveform,p.osc_3_waveform="Square","Square"
    p.osc_1_linear_fm,p.osc_3_linear_fm=465.,195.
    p.osc_1_pulse_depth,p.osc_3_pulse_depth=.26,.19
    p.osc_1_pwm_source=p.osc_3_pwm_source="Off"
    p.attenuator_1_input,p.attenuator_1_control,p.attenuator_1_amount="Osc 2","Filter env",0.
    p.route_1_input,p.route_1_amount="Aux triangle",.37
    p.route_2_input,p.route_2_amount="Filter env",.52
    sockets=[sockets[0],"mult_1_jack_2_oscillator","mult_1_jack_3_oscillator",sockets[3],
             sockets[4],sockets[5],"mult_2_jack_3_oscillator","mult_2_jack_4_oscillator"]
    values=["Atten 1","Osc 1 FM","Osc 3 FM","Off","Route 1","Route 2","Osc 1 PWM","Osc 3 PWM"]
else:
    p.attenuator_1_input="Filter env"
    p.attenuator_1_amount=.43
    p.route_1_input,p.route_1_amount="Osc 1",.58
    p.route_2_input,p.route_2_amount="Osc 3",.46
    values=["Atten 1","CV Cutoff 1","CV Cutoff 2","CV Delay mix",
            "Route 1","Route 2","Audio VCF 1","Audio VCF 2"]
plain = dest/(title+" direct.vstpreset" if osc or gate or timing else "Glass direct.vstpreset")
plain.write_bytes(p.preset_data)
dry = render(p,127)
for name,value in zip(sockets,values):
    setattr(p,name,value)
patched.write_bytes(p.preset_data)
wet = render(p,127)
q = load_plugin(plugin)
q.load_preset(str(patched))
assert all(getattr(q,n)==v for n,v in zip(sockets,values))
assert np.array_equal(wet,render(q,512))
assert np.std(wet-dry)>.001
for group in (0,4):
    q.load_preset(str(patched))
    for name in sockets[group:group+4]:
        setattr(q,name,"Off")
    assert np.std(wet-render(q,256))>.0001
for name in sockets:
    setattr(q,name,"Off")
assert np.array_equal(dry,render(q,256))
print("Preset recall, independent mult effects and disconnect null PASS")

bed = np.zeros_like(dry)
for name in ("Sub","Air","Chords","Kick","Clap","Hats"):
    sr,pcm=wavfile.read(root/"atlanta"/f"{name}.wav")
    assert sr==rate and pcm.dtype==np.int32
    bed+=pcm[180000:360000].astype(float)/2147483647
bells,levels=compare([dry,wet])
gain=.34/max(np.max(abs(x)) for x in bells)
mixes=[bed+gain*x for x in bells]
for x in mixes:
    x[:96]*=np.linspace(0,1,96)[:,None]
    x[-960:]*=np.linspace(1,0,960)[:,None]
with ZipFile(root/("Bentriarch-"+title+".zip"),"w",ZIP_DEFLATED) as z:
    for file in (plain,patched,score):
        z.write(file,file.name)
    for tag,pair,metrics in (("Bells",bells,levels),("Beat",*compare(mixes))):
        name=title+"-"+tag
        export(dest,name,(("Direct " if osc or gate or timing else "Glass ")+tag,title+" "+tag),pair,metrics)
        audio=root/(name+".wav")
        page=root/(name+"-ABX.html")
        sr,pcm=wavfile.read(audio)
        assert sr==rate and pcm.shape==(360000,2)
        parts=np.split(pcm.astype(float)/32767,2)
        assert player([parts])[0]==page.read_text()
        measured=[measure(x) for x in parts]
        assert abs(measured[0][0]-measured[1][0])<.1 and max(m[1] for m in measured)<-1
        print(tag,"blind player and matched PCM16 PASS",measured)
        for file in (audio,page):
            z.write(file,file.name)
    z.writestr("Play.txt","""Pendulum | Bentriarch 0.74 | 128 BPM
Play Pendulum.mid with Pendulum direct, then Pendulum in a fresh instance.
Loading either preset replaces the sequence bank.
After 3.75 seconds Mult 1 synchronizes the main LFO and delay to Aux square.
Mult 2 sends the main LFO to both filter cutoffs.
Choose CV > Mults and remove Route 1 to hear the clocks run independently.
Both blind tests use software renders with matched loudness.
""" if timing else """Relay | Bentriarch 0.72 | 128 BPM
Load Relay direct in a fresh instance and play Relay.mid. Then load Relay.
Both presets replace the sequence bank. The mults enter at 3.75 seconds.
Mult 1 sends a key gate shaped by the auxiliary square to both triggers.
Mult 2 adds the main LFO to the filter trigger and cutoff.
Use CV > Mults to disconnect the sources and restore the original gates.
Both blind comparisons use the VST3.
""" if gate else """Filament | Bentriarch 0.67 | 128 BPM
Use a fresh instance. Both presets replace the sequence bank.
Play Filament.mid with Filament direct and then Filament.
At 3.75 seconds the delay and beat stay fixed while both mults connect.
Mult 1 feeds oscillator 2 through an envelope into FM on 1 and 3.
Mult 2 sums the auxiliary triangle and filter envelope into both widths.
Open Audio and click Mult 1 or Mult 2 to inspect the connections.
The two offline blind comparisons use software renders.
""" if osc else """Prism | Bentriarch 0.50 | 128 BPM
Use a fresh instance. Load Glass direct and play Prism.mid, then load Prism.
Both presets replace the sequence bank. Only the eight mult sockets change.
At 3.75 seconds Mult 1 sends the filter envelope to both cutoffs and delay mix.
Mult 2 combines oscillators 1 and 3 and feeds both filter inputs.
In CV > Mults, remove Route 2 to hear the higher partial disappear.
Try changing Attenuator 1 amount to vary the echo on each attack.
Both stereo mixes share identical backing. The blind pages run offline.
""")
