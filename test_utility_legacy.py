"""Compare the previous public development bank with a new plugin binary."""
from pathlib import Path
import sys

import mido
import numpy as np
from pedalboard import load_plugin

old, new = (Path(x).resolve() for x in sys.argv[1:])
presets = sorted((old.parent/"Factory sounds").glob("*.vstpreset"))
assert len(presets) in (17,18,19,20)
for preset in presets:
    events = []
    t = 0.
    for message in mido.MidiFile(preset.with_suffix(".mid")):
        t += message.time
        if t >= 6:
            break
        if not message.is_meta:
            events.append((bytes(message.bytes()), t))
    a, b = load_plugin(str(old)), load_plugin(str(new))
    a.load_preset(str(preset))
    # Deliberately start the new instance with live patches on all six rows.
    for name in b.parameters:
        if name.endswith("_audio_out"):
            setattr(b, name, "VCA 2")
    if "bass_anchor" in b.parameters:
        b.bass_anchor = "250 Hz"
    if "mono_priority" in b.parameters:
        b.mono_priority, b.glide_type, b.gated_glide = "High note", "Exponential", True
    returns = [name for name in b.parameters if name.endswith("_return")]
    for name in returns:
        setattr(b, name, "Euro R")
    if "clock_input_pulses" in b.parameters:
        b.clock_input_pulses = "48 PPQN"
    if "sequence_keyboard" in b.parameters:
        b.sequence_keyboard,b.pattern_cv_only = "Independent",True
    if "send_keys" in b.parameters:
        b.send_keys = b.send_arp_seq = True
        b.midi_output_channel = "Channel 16"
    if "velocity_curve" in b.parameters:
        b.velocity_curve, b.send_wheels = "Soft", True
    if "send_program_changes" in b.parameters:
        b.send_program_changes, b.receive_program_changes = True, False
    if "tuning_table" in b.parameters:
        b.tuning_table = "Table 32"
    if "panel_cc_output" in b.parameters:
        b.panel_cc_output, b.panel_cc_input = "Send 14 bit", "Read 14 bit"
    if "midi_clock_input" in b.parameters:
        b.midi_clock_input = "MIDI in - Clock + Run"
        b.midi_clock_output = "MIDI out - Clock + Run"
    if "release_chord" in b.parameters:
        b.release_chord = True
    if "mixer_taper" in b.parameters:
        b.mixer_taper = 1.12
    if "hq_drive" in b.parameters:
        b.hq_drive=True
    if "organic_drift" in b.parameters:
        b.organic_drift=True
    if "interstage_saturation" in b.parameters:
        b.interstage_saturation=True
    if "mixer_dc_coupling" in b.parameters:
        b.mixer_dc_coupling = True
    if "free_wave_outputs" in b.parameters:
        b.free_wave_outputs = True
        for osc in range(1,5):
            for jack in ("fm","pwm"):
                setattr(b,f"osc_{osc}_{jack}_utility","Route 3")
    if "resonance_boost" in b.parameters:
        b.resonance_boost = True
    sockets = [name for name in b.parameters if name.startswith("mult_") and "_socket_" in name]
    wave_sockets = [name for name in b.parameters if name.startswith("mult_") and name.endswith("_oscillator")]
    trigger_sockets = [name for name in b.parameters if name.startswith("mult_") and name.endswith("_trigger")]
    timing_sockets = [name for name in b.parameters if name.startswith("mult_") and name.endswith("_timing")]
    for name in timing_sockets:
        setattr(b,name,"Arp clock")
    for name in trigger_sockets:
        setattr(b,name,"Amp trigger")
    for name in wave_sockets:
        setattr(b,name,"Osc 4 PWM")
    for name in sockets:
        setattr(b, name, "Route 3")
    if "independent_delay_tap" in b.parameters:
        b.independent_delay_tap = b.long_delay = True
        b.delay_tempo = 75.
    if "bucket_delay" in b.parameters:
        b.bucket_delay = "BBD dark"
    if "mixer_knee" in b.parameters:
        b.mixer_negative_limit, b.mixer_positive_limit, b.mixer_knee = .29,.61,.58
    clock_jacks = ("step_clock_utility","step_reset_utility","run_gate_utility",
                   "lfo_sync_utility","delay_sync_utility","filter_trigger_route","amp_trigger_route")
    for key in clock_jacks:
        if key in b.parameters:
            setattr(b,key,"Route 3")
    if "deep_tone" in b.parameters:
        b.deep_tone = True
    if "morph_mixer" in b.parameters:
        b.morph_mixer = True
    links = [k for k in b.parameters if k.endswith(("_input_link","_gain_link"))]
    for k in links:
        setattr(b,k,"Clock Out")
    b.load_preset(str(preset))
    for k in links:
        assert getattr(b,k) == getattr(a,k,"Direct")
    if "morph_mixer" in b.parameters:
        assert b.morph_mixer == getattr(a,"morph_mixer",False)
    if "deep_tone" in b.parameters:
        assert b.deep_tone == getattr(a,"deep_tone",False)
    for key in clock_jacks:
        if key in b.parameters:
            assert getattr(b,key)==getattr(a,key,"Direct")
    if "mixer_knee" in b.parameters:
        for key,default in (("mixer_negative_limit",.4),("mixer_positive_limit",.9),("mixer_knee",.72)):
            assert abs(getattr(b,key)-getattr(a,key,default)) < .0001
    if "bucket_delay" in b.parameters:
        assert b.bucket_delay == getattr(a,"bucket_delay","Off")
    if "independent_delay_tap" in b.parameters:
        assert b.independent_delay_tap == getattr(a,"independent_delay_tap",False)
        assert b.long_delay == getattr(a,"long_delay",False)
        assert b.delay_tempo == getattr(a,"delay_tempo",120.)
    for name in sockets + wave_sockets + trigger_sockets + timing_sockets:
        assert getattr(b,name)==getattr(a,name,"Off")
    if "mixer_taper" in b.parameters:
        assert b.mixer_taper == getattr(a, "mixer_taper", 3.)
    if "resonance_boost" in b.parameters:
        assert b.resonance_boost == getattr(a,"resonance_boost",False)
    if "free_wave_outputs" in b.parameters:
        assert b.free_wave_outputs == getattr(a,"free_wave_outputs",False)
        for osc in range(1,5):
            for jack in ("fm","pwm"):
                name=f"osc_{osc}_{jack}_utility"
                assert getattr(b,name)==getattr(a,name,"Direct")
    if "hq_drive" in b.parameters:
        assert b.hq_drive == getattr(a,"hq_drive",False)
    if "organic_drift" in b.parameters:
        assert b.organic_drift == getattr(a,"organic_drift",False)
    if "interstage_saturation" in b.parameters:
        assert b.interstage_saturation == getattr(a,"interstage_saturation",False)
    if "mixer_dc_coupling" in b.parameters:
        assert b.mixer_dc_coupling == getattr(a, "mixer_dc_coupling", False)
    if "release_chord" in b.parameters:
        assert b.release_chord == getattr(a, "release_chord", False)
    if "midi_clock_input" in b.parameters:
        assert b.midi_clock_input == getattr(a, "midi_clock_input", "MIDI in - Off")
        assert b.midi_clock_output == getattr(a, "midi_clock_output", "MIDI out - Off")
    if "panel_cc_output" in b.parameters:
        assert b.panel_cc_output == getattr(a, "panel_cc_output", "Send off")
        assert b.panel_cc_input == getattr(a, "panel_cc_input", "Read off")
    if "tuning_table" in b.parameters:
        assert b.tuning_table == getattr(a, "tuning_table", "0  Equal temperament")
    if "send_program_changes" in b.parameters:
        assert b.send_program_changes == getattr(a, "send_program_changes", False)
        assert b.receive_program_changes == getattr(a, "receive_program_changes", True)
    if "velocity_curve" in b.parameters:
        assert b.velocity_curve == getattr(a, "velocity_curve", "Linear")
        assert b.send_wheels == getattr(a, "send_wheels", False)
    if "send_keys" in b.parameters:
        assert b.send_keys == getattr(a, "send_keys", False)
        assert b.send_arp_seq == getattr(a, "send_arp_seq", False)
        assert b.midi_output_channel == getattr(a, "midi_output_channel", "Channel 1")
    if "sequence_keyboard" in b.parameters:
        assert b.sequence_keyboard == getattr(a,"sequence_keyboard","Middle C")
        assert b.pattern_cv_only == getattr(a,"pattern_cv_only",False)
    if "clock_input_pulses" in b.parameters:
        assert b.clock_input_pulses == getattr(a, "clock_input_pulses", "One step")
    for name in returns:
        assert getattr(b, name) == getattr(a, name, "Direct")
    if "bass_anchor" in b.parameters:
        assert b.bass_anchor == getattr(a, "bass_anchor", "Off")
    if "mono_priority" in b.parameters:
        assert b.mono_priority == "Last note" and b.glide_type == "Fixed time"
        assert not b.gated_glide
    names = [name for name in b.parameters if name.endswith("_audio_out")]
    assert len(names) == 6
    for name in names:
        assert getattr(b, name) == getattr(a, name, "Off")
    if "utility_oversampling" in b.parameters:
        assert bool(b.utility_oversampling) == bool(getattr(a, "utility_oversampling", preset.stem != "Glass Alloy"))
    x, y = [p(events, duration=6., sample_rate=48000, buffer_size=127) for p in (a, b)]
    assert np.std(x) > .0001 and np.array_equal(x, y), preset
    print(preset.stem, "six seconds sample-identical PASS", flush=True)
print(len(presets), "legacy presets and all six audio destinations restored")
