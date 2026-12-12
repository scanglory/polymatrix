"""Narrow pulse through the entire engine, at two drive levels."""
from pathlib import Path
import subprocess
import numpy as np

pitches = (1760,2217,2794,3322,3520,3729,4186,5274,6645)
cpp = """
#include "Engine.h"
#include <fstream>
int main(){
 std::ofstream file("build/narrow.f32",std::ios::binary);
 for(int rate:{44100,48000,96000})for(int pitch:{PITCHES})for(int drive:{1,7}){
   Engine e(rate,0.155f);
   e.wave=4; e.drive=drive; e.cutoff=16000; e.count=1;
   e.cents[0]=1200*std::log2(pitch/3520.f);
   e.candidate=1; e.factor=4; e.spacing=0; e.on(105);
   for(int i=-rate/4;i<rate;i++){
     float x=e.tick()[0];
     if(i>=0)file.write(reinterpret_cast<char*>(&x),4);
   }
 }
 return file.good()?0:1;
}
""".replace("PITCHES", ",".join(map(str,pitches)))
subprocess.run(["clang++","-O3","-std=c++20","-x","c++","-","-o","build/narrow"],input=cpp,text=True,check=True)
subprocess.run(["build/narrow"],check=True)
print("sample_rate pitch_Hz drive1_dBc drive7_dBc")
with Path("build/narrow.f32").open("rb") as f:
    for rate in (44100,48000,96000):
        for pitch in pitches:
            data=np.fromfile(f,"<f4",rate*2).reshape(2,rate)
            spec=abs(np.fft.rfft(data*np.hanning(rate)))
            level=np.linalg.norm(spec[:,pitch-3:pitch+4],axis=1)
            for h in range(0,rate//2+1,pitch):
                spec[:,max(0,h-3):h+4]=0
            residual=20*np.log10(np.linalg.norm(spec,axis=1)/level)
            print(rate,pitch,*residual.round(2))
            assert np.isfinite(residual).all() and level.min()>50
            assert residual[0]<-55 and residual[1]<-43
