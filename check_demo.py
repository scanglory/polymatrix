"""Measure the four sections of the rendered audio independently of LFO state."""
import wave
import numpy as np

with wave.open("build/Bentriarch-08.wav") as f:
    assert f.getframerate()==48000 and f.getnframes()==12*48000
    x=np.frombuffer(f.readframes(f.getnframes()),"<i2").reshape(4,-1,2)/32768.
    assert abs(x).max()<.8
print("section pitch_range_cents H6_to_H1_range_dB treble_to_bass_range_dB")
for section, label in zip(x,["static","vibrato","PWM","filter"]):
    features=[]
    for start in range(24000,112800,960):
        frame=section[start:start+4800,0]
        spec=abs(np.fft.rfft(frame*np.hanning(len(frame)),96000))
        pitch=(300+np.argmax(spec[300:360]))/2
        h6=spec[1900:2060].max()/spec[300:360].max()
        brightness=np.linalg.norm(spec[4000:16000])/np.linalg.norm(spec[100:1500])
        features.append([1200*np.log2(pitch),20*np.log10(h6),20*np.log10(brightness)])
    swings=np.ptp(features,axis=0)
    print(label,*swings.round(2))
    assert np.isfinite(swings).all()
    if label=="static":assert swings[0]<12
    if label=="vibrato":assert swings[0]>50
    if label=="PWM":assert swings[1]>10
    if label=="filter":assert swings[2]>20
