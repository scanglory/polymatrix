"""Compare a pair of isolated one-second notes with at least 500 ms of release."""
import argparse
import hashlib
import json
import wave
from pathlib import Path
import numpy as np


def load(path):
    with wave.open(str(path)) as f:
        width, rate = f.getsampwidth(), f.getframerate()
        if width not in (2, 3) or f.getnchannels()!=2:
            raise ValueError("Use stereo PCM16 or PCM24 WAV")
        data = f.readframes(f.getnframes())
    if width == 3:
        b = np.frombuffer(data, np.uint8).reshape(-1,3).astype(np.int32)
        samples = ((b[:,0] | b[:,1]<<8 | b[:,2]<<16)<<8)>>8
    else:
        samples = np.frombuffer(data, "<i2")
    return rate, samples.reshape(-1,2)/float(1<<(8*width-1))


def db(x):
    return 20*np.log10(np.maximum(x,1e-9))


def align(x, rate):
    peak = np.max(abs(x))
    if peak < 1e-5 or peak >= .9999:
        raise ValueError("Silent or near full-scale audio")
    onset = int(np.flatnonzero(np.max(abs(x),axis=1) >= peak*.05)[0])
    x = x[onset:onset+3*rate//2]
    if len(x)!=3*rate//2:
        raise ValueError("Need 1.5 seconds of audio after onset")
    rms = np.mean(x*x)**.5
    return onset, rms, x/rms


def measure(x,rate):
    # Pool channel power, preserving stereo phase and onset relationships.
    bins = x.reshape(150,-1,2)
    env = np.mean(bins**2,axis=(1,2))**.5
    mid = x[rate//4:3*rate//4]
    power = np.mean(abs(np.fft.rfft(mid*np.hanning(len(mid))[:,None],axis=0))**2,axis=1)
    fundamental = 2*(80+np.argmax(power[80:141]))
    harmonics = []
    for n in range(1,17):
        center = n*fundamental//2
        radius = 3+n
        harmonics.append(power[center-radius:center+radius+1].sum()**.5)
    return dict(fundamental_hz=int(fundamental),
                harmonics_dbc=(db(harmonics)-db(harmonics[0])).round(2).tolist(),
                first_90pct_ms=int(10*np.argmax(env[:100]>=.9*env[:100].max())),
                rms_db_at_10_200_900_1100_1400ms=db(env[[1,20,90,110,140]]).round(2).tolist(),
                stereo_correlation=round(float(np.corrcoef(x.T)[0,1]),5) if np.all(x.std(0)>0) else None)


def compare(ref,candidate):
    rate,a = load(ref)
    other,b = load(candidate)
    if rate!=other:
        raise ValueError("Match sample rates before comparing")
    ia,ra,a = align(a,rate)
    ib,rb,b = align(b,rate)
    return dict(rate=rate,sha256=[hashlib.sha256(p.read_bytes()).hexdigest() for p in (ref,candidate)],
                onsets_frames=[ia,ib],candidate_gain_db=round(float(db(ra/rb)),4),
                reference=measure(a,rate),candidate=measure(b,rate))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference",type=Path)
    parser.add_argument("candidate",type=Path)
    args=parser.parse_args()
    print(json.dumps(compare(args.reference,args.candidate),indent=2,allow_nan=False))
