#pragma once
#include <algorithm>
#include <cmath>

struct Decimator {
    // 31-tap Blackman-windowed halfband sinc, centre 0.5, each
    // polyphase branch normalized to unity DC after interpolation gain.
    struct History {
        float z[16]{};
        void push(float x) noexcept {
            for (int i=15; i>0; --i) z[i]=z[i-1];
            z[0]=x;
        }
        float fir() const noexcept {
            constexpr float h[] = {-0.00007463903f, 0.00085393959f,
                -0.00322899957f, 0.00878936037f, -0.02017080492f,
                 0.04246806344f,-0.09191100803f, 0.31327408815f};
            float y=0;
            for (int i=0;i<8;++i) y+=h[i]*(z[i]+z[15-i]);
            return y;
        }
    };
    History even, odd;
    float down(float a,float b,bool oddPhase=false) noexcept {
            even.push(a);
            // Even phase needs the preceding odd input, not the current one.
            const float y=oddPhase ? 0.f : even.fir()+0.5f*odd.z[7];
            odd.push(b);
            return oddPhase ? odd.fir()+0.5f*even.z[7] : y;
    }
};

// Original four-pole low-pass and high-pass experiments. Use one instance per channel.
// Start fresh (Filter{}) when changing sample rate, mode, model or oversampling.
// Cutoff denotes each pole's corner, not the cascade's -3 dB frequency.
struct Filter {
private:
    struct Halfband {
        Decimator::History up;
        Decimator decimator;
        template<class Process>
        float pair(float x, Process process, bool oddPhase) noexcept {
            up.push(x);
            const float a=process(2*up.fir());
            const float b=process(up.z[7]);
            return decimator.down(a,b,oddPhase);
        }
    } outer, inner;
    float state[4]{};

    // Smooth bounded saturator with unit small-signal slope.
    static float clip(float x) noexcept { return x/std::sqrt(1.f+x*x); }

    float step(float x, float g, float k, int model, bool boostedHP, float stage) noexcept {
        // A trapezoidal one-pole stage has y = g*x + (1-g)*state.
        // Compute the instantaneous cascade output at zero input.
        float bias=0;
        for (float s:state) bias=s+g*(bias-s);
        const float gain=g*g*g*g;
        float u;
        if (model==0) {
            // Input saturation, then closed-form linear resonant feedback.
            u=(clip(x)-k*bias)/(1.f+k*gain);
        } else if (boostedHP && model==1) {
            // High-pass poles have near-unit feedthrough at low cutoff.
            // Solve the unclipped node a + loop*clip(a) = drive instead.
            // The linearized root starts between zero and the true root.
            // Newton steps approach it monotonically by symmetry and concavity.
            const float drive=x-k*bias, loop=k*gain;
            float a=drive/(1.f+loop);
            for (int i=0;i<8;++i) {
                const float slope=1.f/std::sqrt(1.f+a*a);
                const float error=a+loop*(a*slope)-drive;
                if (std::abs(error)<1.e-7f) break;
                a-=error/(1.f+loop*slope*slope*slope);
            }
            u=clip(a);
        } else {
            // 1: saturate the summing node. 2: additionally compress the
            // signals between stages. Solve u=clip(x-k*y4(u)) implicitly.
            // The residual is increasing with slope >=1. Safeguard Newton
            // with the known [-1,1] bracket and a bounded iteration count.
            float lo=-1, hi=1;
            u=clip(x-k*bias);
            for (int n=0;n<8;++n) {
                float y=bias+gain*u, dy=gain;
                if (model==2) {
                    y=u; dy=1;
                    for (int i=0;i<4;++i) {
                        y=state[i]+g*(y-state[i]);
                        dy*=g;
                        if (i!=3) {
                            // Interstage transfer x/sqrt(1+s*x*x), derivative r^3.
                            // Use the same depth for the solver and state update.
                            const float r=1.f/std::sqrt(1.f+stage*y*y);
                            y*=r;
                            dy*=r*r*r;
                        }
                    }
                }
                const float a=x-k*y;
                const float r=1.f/std::sqrt(1.f+a*a);
                const float error=u-a*r;
                if (std::abs(error)<1.e-6f) break;
                if (error>0) hi=u; else lo=u;
                const float next=u-error/(1.f+k*dy*r*r*r);
                u=(next>=lo && next<=hi) ? next : (lo+hi)*0.5f;
            }
        }
        for (int i=0;i<4;++i) {
            const float d=g*(u-state[i]);
            u=state[i]+d;
            state[i]=u+d;
            if (model==2 && i!=3) u=u/std::sqrt(1.f+stage*u*u);
        }
        return u;
    }
public:
    // Extended mode crosses the four-pole oscillation threshold at high resonance.
    // FIR round-trip latency is 0, 15 or 22 base-rate samples respectively.
    float tick(float input,float cutoffHz,float resonance01,float rateHz,
               int candidate0to2,int factor1or2or4,bool highpass=false,bool wide=false,
               float boost=0.f,float stage=1.f) noexcept {
        const int os=factor1or2or4==4 ? 4 : factor1or2or4==2 ? 2 : 1;
        const float t=std::tan(3.14159265f*std::clamp(cutoffHz/rateHz,0.00001f,0.45f)/os);
        const float g=t/(1.f+t);
        const float normal=wide && !highpass ? 4.32f : 3.85f;
        // The small-signal oscillation threshold is k = 4. Linear feedback
        // cannot limit oscillation, so keep candidate zero below threshold.
        const float limit=candidate0to2==0 ? 3.85f : std::lerp(normal,5.f,boost);
        const float k=limit*std::clamp(resonance01,0.f,1.f);
        auto run=[&](float x) noexcept {
            if(!highpass)return step(x,g,k,candidate0to2,false,stage);
            // Spectral reversal of every trapezoidal pole, z -> -z.
            // The complementary coefficient preserves the corner frequency.
            // Negate each unit delay inside the oversampling loop.
            float y=step(x,1.f/(1.f+t),k,candidate0to2,boost>0,stage);
            for(float& z:state)z=-z;
            return y;
        };
        if (os==1) return run(input);
        return outer.pair(input,[&](float x) noexcept {
            return os==4 ? inner.pair(x,run,true) : run(x);
        },false);
    }
};
