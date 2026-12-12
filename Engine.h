#pragma once
#include "Filter.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <vector>

// One shared gate, filter pair and VCA. Construct/reset off the audio thread.
// Controls and MIDI are written by the render thread at sample boundaries.
struct Engine {
    int candidate=0, factor=2, route=2, wave=0, count=4;
    float cutoff=2000, res=0.3f, drive=1, noise=0, drift=0, detune=3, delay=0, envAmount=0;
    std::array<float,4> cents{}, gain{1,1,1,1};
    bool harmonicTop=true;
    int sourceFactor=4; // oscillator and mixer, fixed per run
    float bendCents=0;
    float spacing=0.35f; // first cutoff offset in octaves
    float feedback=0.45f, depthMs=2.0f;
    bool resetPhase=false; // first note after complete release only

    struct ADSR {
        float attack, decay, sustain, release; // linear segments in seconds
        float value=0, step=0;
        enum Stage { idle, rise, fall, hold, tail } stage=idle;
        void start(float dt) noexcept {
            stage=rise;
            step=(1-value)*dt/std::max(dt,attack);
        }
        void stop(float dt) noexcept {
            stage=tail;
            step=value*dt/std::max(dt,release);
        }
        float next(float dt) noexcept {
            switch(stage) {
                case rise:
                    if ((value+=step)>=1) { value=1; stage=fall; }
                    break;
                case fall:
                    if ((value-=(1-sustain)*dt/std::max(dt,decay))<=sustain) {
                        value=sustain; stage=hold;
                    }
                    break;
                case tail:
                    if ((value-=step)<=0) { value=0; stage=idle; }
                    break;
                default: break;
            }
            return value;
        }
    };
    ADSR amp{0.008f,0.15f,0.76f,0.18f}, contour{0.025f,0.35f,0.25f,0.20f};

    explicit Engine(double sampleRate,float duty=0.25f)
        : rate(static_cast<float>(sampleRate)), dt(1/rate),
          alpha(1-std::exp(-dt/0.004f)), line(static_cast<int>(rate*0.5f)+4) {
        pulseWidth=std::clamp(duty,0.05f,0.95f);
        for(int k=1;k<=40;++k){
            pulseSin[k]=std::sin(tau*k*pulseWidth);
            pulseCos[k]=std::cos(tau*k*pulseWidth);
        }
    }

    void on(int midi) noexcept {
        if (midi<0 || midi>127) return;
        if (!held) {
            if (resetPhase && amp.stage==ADSR::idle) phase={};
            amp.start(dt);
            contour.start(dt);
        }
        erase(midi);
        notes[held++]=midi;
        assign();
    }
    void off(int midi) noexcept {
        if (!held) return;
        erase(midi);
        if (held) assign();
        else { amp.stop(dt); contour.stop(dt); }
    }

    std::array<float,2> tick() noexcept {
        float amplitude=amp.next(dt), shape=contour.next(dt);
        float spread=smooth(det,detune), wander=smooth(driftAmount,drift);
        for(int j=0;j<5;++j) smooth(weights[j],j==wave?1.f:0.f);
        int os=sourceFactor==8?8:sourceFactor==4?4:sourceFactor==2?2:1;
        std::array<float,4> steps{};
        int n=std::clamp(count,1,4);
        for (int i=0;i<4;++i) {
            // Independent slow pitch wander. Detune is the outer pair's offset in cents.
            lfo[i]+=dt*(0.13f+0.057f*i);
            if (lfo[i]>=1) lfo[i]-=1;
            float offset=bendCents+cents[i]+(n==1?0:spread*(2.f*i/(n-1)-1))
                          +wander*std::sin(tau*lfo[i]);
            float hz=440*std::exp2((pitch[i]-69+offset*0.01f)/12);
            steps[i]=smooth(increment[i],std::clamp(hz*dt,1e-7f,0.45f))/os;
            smooth(level[i],i<n?gain[i]:0.f);
        }
        seed=1664525u*seed+1013904223u;
        const float noiseSample=smooth(hiss,noise)*(float(seed>>8)/8388608.f-1);
        const float inputGain=0.34f*smooth(pre,drive);
        auto source=[&]() noexcept {
          float sum=noiseSample;
          for(int i=0;i<4;++i){
            float inc=steps[i];
            float p=static_cast<float>(phase[i]), q=p<0.5f?p+0.5f:p-0.5f;
            float edge=blep(p,inc);
            float saw=2*p-1-edge;
            float square=(p<0.5f?1.f:-1.f)+edge-blep(q,inc);
            float tri=1-4*std::abs(p-0.5f)+4*inc*(blamp(p,inc)-blamp(q,inc));
            float late=p<pulseWidth?p+(1-pulseWidth):p-pulseWidth;
            float pulse=2*((p<pulseWidth?1.f:0.f)-pulseWidth)+edge-blep(late,inc);
            float signal=weights[0]*saw+weights[1]*square+weights[2]*tri
                         +weights[3]*std::sin(tau*p)+weights[4]*pulse;
            // Crossfade to a finite Fourier series with a lower crossover for narrow pulses.
            // Taper partials before Nyquist to avoid steps during pitch bends.
            float step=inc*os;
            float start=pulseWidth<0.2f?0.0125f:0.025f;
            if(harmonicTop && step>start && level[i]!=0){
                float blend=std::min(1.f,(step-start)*(2.5f/start));
                signal=std::lerp(signal,partialSum(p,step,tri),blend);
            }
            sum+=signal*level[i];
            phase[i]+=inc;
            if(phase[i]>=1) phase[i]-=1;
        }
          return std::tanh(sum*inputGain);
        };
        auto pair=[&]() noexcept {
            float a=source();
            return sourceInner.down(a,source());
        };
        auto four=[&]() noexcept {
            float a=pair();
            return sourceMiddle.down(a,pair());
        };
        float x;
        if(os==8){
            float a=four();
            x=pulseWidth<0.2f?guard.down(a,four()):sourceOuter.down(a,four());
        } else if(os==4){
            float a=pair();
            x=pulseWidth<0.2f?guard.down(a,pair()):sourceOuter.down(a,pair());
        } else if(os==2)x=pair();
        else x=source();
        float f=smooth(freq,cutoff)*std::exp2(shape*smooth(amount,envAmount));
        float g=f;
        f*=std::exp2(smooth(space,spacing));
        float r=std::clamp(smooth(peak,res),0.f,1.f);
        auto filter=[&](Filter& unit,float sample,float hz) {
            return unit.tick(sample,std::clamp(hz,20.f,rate*0.44f),r,rate,candidate,factor);
        };
        float a=route==2?filter(left,x,f):highpass(x,f,r), b=filter(right,route==0?a:x,g);
        if(route==0) a=b;
        if(route==1) {
            // Align the base-rate highpass to the oversampled LP branch.
            int lag=factor==4?22:factor==2?15:0;
            alignment[cursor]=a;
            a=b=(alignment[(cursor+23-lag)%23]+b)*0.5f;
            cursor=(cursor+1)%23;
        }
        std::array<float,2> out{a*amplitude,b*amplitude};
        echo(out);
        first=false;
        return out;
    }

private:
    static constexpr float tau=2*std::numbers::pi_v<float>;
    const float rate,dt,alpha;
    float pulseWidth;
    std::array<float,41> pulseSin{},pulseCos{};
    bool first=true;
    float smooth(float& state,float target) const noexcept {
        return state=first?target:state+alpha*(target-state);
    }
    float partialSum(float phase01,float step,float tri) const noexcept {
        float s=std::sin(tau*phase01), c=std::cos(tau*phase01);
        float sn=s, cn=c, y=weights[3]*s+weights[2]*tri;
        for(int k=1;k<=40 && k*step<0.49f;++k){
            float a=2/(tau*k);
            float term=-2*a*weights[0]*sn;
            if(k%2)term+=4*a*weights[1]*sn;
            term+=2*a*weights[4]*(pulseSin[k]*cn+(1-pulseCos[k])*sn);
            y+=term*std::clamp((0.49f-k*step)*25,0.f,1.f);
            float next=sn*c+cn*s;
            cn=cn*c-sn*s;
            sn=next;
        }
        return y;
    }
    static float blep(float p,float h) noexcept {
        if(p<h) { float t=1-p/h; return -t*t; }
        if(p>1-h) { float t=1+(p-1)/h; return t*t; }
        return 0;
    }
    static float blamp(float p,float h) noexcept {
        float d=std::min(p,1-p);
        if(d>=h) return 0;
        float t=1-d/h;
        return t*t*t/3;
    }
    std::array<int,128> notes{};
    int held=0;
    void erase(int midi) noexcept {
        for (int i=0;i<held;++i) if (notes[i]==midi) {
            for(int j=i+1;j<held;++j) notes[j-1]=notes[j];
            --held;
            return;
        }
    }
    void assign() noexcept {
        // Last-note priority, duplicate active pitches across spare oscillators.
        int voices=std::min(held,std::clamp(count,1,4));
        for(int i=0;i<4;++i) {
            pitch[i]=notes[held-voices+i%voices];
            if(amp.value==0) increment[i]=440*dt*std::exp2((pitch[i]-69)/12);
        }
    }
    std::array<float,4> pitch{69,69,69,69},increment{},lfo{},level{};
    std::array<float,5> weights{};
    std::array<double,4> phase{};
    std::uint32_t seed=0x217ac45u;
    float freq=0, peak=0, pre=0, amount=0, space=0, det=0, driftAmount=0, hiss=0;
    // Final 2:1 low-pass for the narrow-duty experiment. A guard band
    // keeps mixer products away from Nyquist before nonlinear filtering.
    struct Guard {
        static constexpr int size=95;
        float history[size]{},coeff[size]{};
        int pos=0;
        Guard(){
            double total=0;
            for(int i=0;i<size;++i){
                int d=i-size/2;
                double w=0.42-0.5*std::cos(2*std::numbers::pi*i/(size-1))+0.08*std::cos(4*std::numbers::pi*i/(size-1));
                coeff[i]=d?float(w*std::sin(0.39*std::numbers::pi*d)/(std::numbers::pi*d)):0.39f;
                total+=coeff[i];
            }
            for(auto& v:coeff)v/=total;
        }
        float down(float a,float b) noexcept {
            history[pos]=a;
            pos=(pos+1)%size;
            history[pos]=b;
            pos=(pos+1)%size;
            float y=0;
            for(int i=0;i<size;++i)y+=coeff[i]*history[(pos+i)%size];
            return y;
        }
    } guard;
    Decimator sourceInner,sourceMiddle,sourceOuter;
    Filter left{},right{};
    int cursor=0;
    std::array<float,23> alignment{};
    float bandState=0, lowState=0;
    // Temporary two-pole TPT SVF for the HP branch, not a ladder model.
    float highpass(float x,float hz,float resonance) noexcept {
        float g=std::tan(tau*0.5f*std::clamp(hz*dt,0.0001f,0.44f));
        float k=1.4142f-1.15f*resonance;
        float high=(x-(k+g)*bandState-lowState)/(1+g*(k+g));
        float band=bandState+g*high;
        bandState=band+g*high;
        lowState+=2*g*band;
        return high;
    }
    std::vector<std::array<float,2>> line;
    int write=0;
    float mod=0,wet=0,regen=0,depth=0;
    std::array<float,2> color{};
    // Fractional taps and one-pole darkening only. No BBD clock or compander model.
    void echo(std::array<float,2>& out) noexcept {
        mod+=dt*0.37f;
        if(mod>=1) mod-=1;
        float swing=std::sin(tau*mod)*smooth(depth,std::clamp(depthMs,0.f,10.f))*0.001f;
        smooth(wet,std::clamp(delay,0.f,1.f));
        smooth(regen,std::clamp(feedback,-0.92f,0.92f));
        int size=static_cast<int>(line.size());
        for(int i=0;i<2;++i) {
            float pos=write-rate*(i?0.312f-swing:0.235f+swing);
            if(pos<0) pos+=size;
            int j=static_cast<int>(pos);
            float tap=std::lerp(line[j][i],line[j+1==size?0:j+1][i],pos-j);
            color[i]+=(1-std::exp(-tau*4500*dt))*(tap-color[i]);
            line[write][i]=std::tanh(out[i]+regen*color[i]);
            out[i]+=wet*color[i];
        }
        if(++write==size) write=0;
    }
};
