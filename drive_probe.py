"""Compare energy away from the intended harmonics at the raw mixer and VCA."""
import csv
import numpy as np

def energy(x,spacing):
    n=len(x)
    power=np.abs(np.fft.rfft(x*np.hanning(n)))**2
    f=np.arange(len(power))
    keep=abs(f-spacing*np.rint(f/spacing))<=3
    power[:4]=0
    return 10*np.log10(power[~keep].sum()/power[keep].sum())

with open('build/drive-probe.f32','rb') as f, open('build/drive-probe.csv') as source, open('build/drive-results.csv','w') as dest:
    rows=csv.DictReader(source)
    result=[]
    writer=csv.writer(dest,lineterminator='\n')
    writer.writerow(rows.fieldnames+['mixer_residual_db','main_residual_db'])
    for row in rows:
        n=int(row['rate'])
        data=np.fromfile(f,dtype=np.float32,count=n*2).reshape(n,2)
        assert np.isfinite(data).all()
        db=[energy(x,7013 if row['source']=='0' else 37) for x in data.T]
        writer.writerow(list(row.values())+[round(v,2) for v in db])
        result.append([*db,float(row['core_pct'])])
    assert len(result)==96 and not f.read()
a=np.array(result).reshape(3,4,2,2,2,3)
for i,name in enumerate(('7013 Hz sine','Low pulse chord','High pulse chord','High saw chord')):
    d=a[:,i,:,1,0,:2]-a[:,i,:,1,1,:2]
    print(name,'drive 7 median reduction mixer/main dB',np.median(d,axis=(0,1)).round(2),'min',d.min(axis=(0,1)).round(2))
print('48 kHz median one-core %',np.median(a[1,:,:,:,:,2],axis=(0,1,2)).round(2))

assert (a[...,0,:2]-a[...,1,:2]).min()>-.1
assert (a[:,1:,:,1,0,0]-a[:,1:,:,1,1,0]).min()>9
for rate in (44100,48000,96000):
    for curve in (0,1):
        db=[]
        tone=[]
        for hq in (0,1):
            x=np.fromfile(f'build/drive-taps/{rate}-{curve}-{hq}.f32',dtype='<f4')
            assert len(x)==rate and np.isfinite(x).all()
            db.append(energy(x,7040))
            tone.append(abs(np.fft.rfft(x)[7040])/rate*2)
        assert min(tone)>.01
        gain=20*np.log10(tone[1]/tone[0])
        print(rate,'asymmetric' if curve else 'symmetric','VST3 residual dB',np.round(db,2),
              'fundamental change dB',round(gain,3))
        assert db[1]<db[0]+.25 and abs(gain)<.3
        if curve: assert db[0]-db[1]>12
