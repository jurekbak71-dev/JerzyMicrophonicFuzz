#pragma once
#include <array>
#include <cmath>
#include <algorithm>
namespace jerzy_mpc {
struct FuzzSettings { float gain=6.f,feedback=.2f,mix=1.f,output=.8f; };
class FuzzCore {
    std::array<float,2> state{};
public:
    void reset() noexcept {state.fill(0.f);}
    void process(const float* const* in,float* const* out,int channels,int frames,FuzzSettings p) noexcept {
        if(!out||frames<=0)return;
        for(int ch=0;ch<std::clamp(channels,0,2);++ch){
            const float* src=in?in[ch]:nullptr;
            float* dst=out[ch];
            float previous=state[ch];
            for(int i=0;i<frames;++i){
                // Original VST3 processing equation and per-channel feedback.
                const float dry=src?src[i]:0.f;
                const float wet=std::tanh(p.gain*(dry+p.feedback*previous));
                previous=wet;
                if(dst)dst[i]=p.output*((1.f-p.mix)*dry+p.mix*wet);
            }
            state[ch]=previous;
        }
    }
};
}
