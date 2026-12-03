#include "mpc_plugin.h"
#include "fuzz_core.h"
class FuzzMPC final:public mpc::Plugin {
    jerzy_mpc::FuzzCore dsp;
    static mpc::PluginInfo description(){
        mpc::PluginInfo i;i.name="Microphonic Fuzz MPC";i.vendor="Jerzy Audio";
        i.uniqueId=MPC_FOURCC('J','M','F','Z');i.version=1000;
        i.numInputs=2;i.numOutputs=2;i.isInstrument=false;return i;
    }
    float norm(int i,float fallback) {
        const float v=getNormalised(i);return std::isfinite(v)?std::clamp(v,0.f,1.f):fallback;
    }
public:
    FuzzMPC():mpc::Plugin(description()){
        addParam(mpc::floatParam("gain","Fuzz Gain",1,30,6,"",2));
        addParam(mpc::floatParam("feedback","Feedback",0,.85f,.2f,"",3));
        addParam(mpc::floatParam("mix","Mix",0,100,100,"%",1));
        addParam(mpc::floatParam("output","Output",0,200,80,"%",1));
    }
    void prepare(double,int) override {dsp.reset();}
    void reset() override {dsp.reset();}
    void process(mpc::ProcessContext& ctx) override {
        if(ctx.numFrames<=0||ctx.numOutputs<=0||!ctx.outputs)return;
        const float* in[2]={ctx.inputs&&ctx.numInputs>0?ctx.inputs[0]:nullptr,ctx.inputs&&ctx.numInputs>1?ctx.inputs[1]:nullptr};
        float* out[2]={ctx.outputs[0],ctx.numOutputs>1?ctx.outputs[1]:nullptr};
        jerzy_mpc::FuzzSettings p{1.f+29.f*norm(0,5.f/29.f),.85f*norm(1,.2f/.85f),norm(2,1.f),2.f*norm(3,.4f)};
        dsp.process(in,out,std::min(2,ctx.numOutputs),ctx.numFrames,p);
    }
};
MPC_PLUGIN_ENTRY(FuzzMPC)
