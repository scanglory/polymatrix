"""Repeat the high-drive A7 gate for the experimental duty at 4x and 8x."""
from pathlib import Path
import subprocess
import numpy as np

# Compare the normal source pipeline to a doubled internal clock including
# filters. Convert the 2x-rate output using the same halfband as the engine.
cpp = """
#include "Engine.h"
#include <fstream>
int main(){
 std::ofstream file("build/narrow.f32",std::ios::binary);
 for(int rate:{44100,48000,96000})for(int scale:{1,2}){
   Engine e(rate*scale,0.155f);
   e.wave=4; e.drive=7; e.cutoff=16000; e.count=1;
   e.candidate=1; e.factor=4; e.spacing=0; e.on(105);
   Decimator down;
   for(int i=-rate/4;i<rate;i++){
     float x=e.tick()[0];
     if(scale==2)x=down.down(x,e.tick()[0]);
     if(i>=0)file.write(reinterpret_cast<char*>(&x),4);
   }
 }
}
"""
subprocess.run(["clang++","-O3","-std=c++20","-x","c++","-","-o","build/narrow"],input=cpp,text=True,check=True)
subprocess.run(["build/narrow"],check=True)
with Path("build/narrow.f32").open("rb") as f:
    for rate in (44100,48000,96000):
        data=np.fromfile(f,"<f4",rate*2).reshape(2,rate)
        spec=abs(np.fft.rfft(data*np.hanning(rate)))
        level=np.linalg.norm(spec[:,3517:3524],axis=1)
        for h in range(0,rate//2+1,3520):
            spec[:,max(0,h-3):h+4]=0
        residual=20*np.log10(np.linalg.norm(spec,axis=1)/level)
        print(rate,"Hz, normal and double engine clock dBc",residual.round(2))
