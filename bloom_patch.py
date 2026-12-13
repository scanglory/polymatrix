digest='6355585909f263ea4e83c6f627661a6181c5ab30334843ea3701b222000e144b'

def program(p):
    # One exploratory patch across the keyboard. Actual settings are unknown.
    p.voice_mode='Mono'
    p.detune=0.
    for i,(foot,tune,level) in enumerate([('16 ft',0,.45),('8 ft',-6,.9),('8 ft',1,.63),('4 ft',-13,.66)],1):
        setattr(p,f'osc_{i}_range',foot)
        setattr(p,f'osc_{i}_tune',float(tune))
        setattr(p,f'osc_{i}_level',level)
    p.cutoff=336.
    p.key_tracking=.35
    p.filter_amount=4.15
    p.filter_attack=1160.
    p.filter_decay=2050.
    p.filter_sustain=0.
    p.resonance=.31
    p.spacing=.62
    p.amp_sustain=.8
    p.attack=38.
