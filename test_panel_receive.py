"""Exercise received CCs independently through Pedalboard."""
from pathlib import Path
import sys
from pedalboard import load_plugin

plugin = Path(sys.argv[1]).resolve()
knobs = {3:"main_rate", 5:"glide", 8:"arp_rate", 9:"noise_high_pass",
         12:"delay_time", 13:"delay_spacing", 14:"swing", 15:"arp_gate",
         16:"osc_2_tune", 17:"osc_3_tune", 18:"osc_4_tune"}
for bits in (7,14):
    for channel in (1,16):
        p = load_plugin(str(plugin))
        p.midi_input_channel = str(channel)
        def render(ch):
            messages = []
            for cc in knobs:
                messages.append((bytes([175+ch,cc,cc*5]),0.))
                messages.append((bytes([175+ch,cc+32,127-cc]),0.))
            p(messages, duration=.02, sample_rate=48000, buffer_size=127)
            return [p.parameters[n].raw_value for n in knobs.values()]
        initial = [p.parameters[n].raw_value for n in knobs.values()]
        assert render(channel)==initial
        p.panel_cc_input = f"Read {bits} bit"
        assert render(17-channel)==initial
        values = render(channel)
        for cc, v in zip(knobs, values):
            expected = cc*5/127 if bits==7 else (cc*5*128+127-cc)/16383
            # Swing and oscillator tuning snap to 2% and 1 cent respectively.
            tolerance = .018 if cc==14 else .00022 if cc>=16 else .00001
            assert abs(v-expected)<tolerance,(cc,v,expected)
        print(bits, "bit input channel",channel,"all 11 knob positions, off and channel isolation PASS")

# The switch threshold is always seven bits even on a 14-bit panel link.
switches = {**{74+i:f"osc_{i+1}_range" for i in range(4)},
            80:"hard_sync",81:"sync_1_to_2",82:"sync_2_to_3",83:"sync_3_to_4",
            85:"glide_type",86:"gated_glide",87:"legato_glide",
            88:"feedback_path",89:"clock",90:"unipolar_square",94:"voice_mode",95:"trigger"}
def position(cc,v):
    if cc in range(74,78):
        return (1+v//32)/4
    band=int(v>=43)+int(v>=85)
    if cc==85: return (.5,0.,1.)[band]
    if cc==94: return band/2
    if cc==88: return 1. if v>=64 else .5
    if cc==89: return 5/6 if v>=64 else 0.
    if cc==90: return float(v<64)
    return float(v>=64)

for bits in (7,14):
    p=load_plugin(str(plugin))
    p.midi_input_channel="16"
    def switch(ch,value):
        events=[(bytes([175+ch,cc,value]),.0004) for cc in switches]
        p(events,duration=.006,sample_rate=48000,buffer_size=127)
    def positions():
        return [p.parameters[name].raw_value for name in switches.values()]
    before=positions()
    switch(16,127)
    assert positions()==before
    p.panel_cc_input=f"Read {bits} bit"
    switch(1,127)
    assert positions()==before
    for value in (0,31,32,42,43,63,64,84,85,95,96,127):
        switch(16,value)
        for cc,actual in zip(switches,positions()):
            assert abs(actual-position(cc,value))<1e-5,(bits,cc,value,actual)
    q=load_plugin(str(plugin))
    q.raw_state=p.raw_state
    for name in switches.values():
        assert getattr(q,name)==getattr(p,name),name
    print(bits,"bit link, 16 switches, 12 boundary values, opt-in, channel isolation and recall PASS")
