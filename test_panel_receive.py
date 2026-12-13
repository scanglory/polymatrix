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
