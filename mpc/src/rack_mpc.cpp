#include "mpc_plugin.h"
#include "../../Source/FuzzEngine.h"
#include "room_fft.h"
#include "factory_native.h"
class RackMPC final: public mpc::Plugin {
    FuzzEngine engine;
    rack::Room room;
    static mpc::PluginInfo description(){
        mpc::PluginInfo i;i.name="Microphonic Fuzz Rack MPC";i.vendor="Jerzy Audio";
        i.uniqueId=MPC_FOURCC('J','M','F','R');i.version=1000;return i;
    }
    float normalized(int i,float d){float v=getNormalised(i);return std::isfinite(v)?std::clamp(v,0.f,1.f):d;}
public:
    RackMPC():mpc::Plugin(description()){
        addParam(mpc::floatParam("gain","Fuzz Gain",1,30,6,"",2));
        addParam(mpc::floatParam("feedback","Feedback",0,0.85,0.2,"",2));
        addParam(mpc::floatParam("mix","Mix",0,1,1,"",2));
        addParam(mpc::floatParam("output","Output",0,2,0.8,"",2));
        addParam(mpc::floatParam("bias","Bias",-1,1,0,"",2));
        addParam(mpc::floatParam("tone","Tone",0,1,0.5,"",2));
        addParam(mpc::floatParam("gate","Gate",0,1,0,"",2));
        addParam(mpc::choiceParam("type","Fuzz Type",{"Si","Ge","LED","BJT"},0));
        addParam(mpc::floatParam("micDistance","Mic Distance",0,1,0.3,"",2));
        addParam(mpc::floatParam("micPosition","Mic Position",0,1,0.5,"",2));
        addParam(mpc::floatParam("micMovement","Mic Movement",0,1,0,"",2));
        addParam(mpc::floatParam("micSensitivity","Mic Sensitivity",0,2,1,"",2));
        addParam(mpc::floatParam("micMode","Mic Mode",0,1,0,"",2));
        addParam(mpc::floatParam("resonance","Resonance",0,1,0.3,"",2));
        addParam(mpc::floatParam("instability","Instability",0,1,0,"",2));
        addParam(mpc::floatParam("filter1Freq","Low Pass",20,20000,5000,"Hz",2));
        addParam(mpc::floatParam("filter1Res","LP Emphasis",0,1,0,"",2));
        addParam(mpc::floatParam("filter2Freq","High Pass",20,20000,80,"Hz",2));
        addParam(mpc::floatParam("filter2Res","HP Emphasis",0,1,0,"",2));
        addParam(mpc::floatParam("tremoloRate","Tremolo Rate",0.1,20,4,"Hz",2));
        addParam(mpc::floatParam("tremoloDepth","Tremolo Depth",0,1,0,"",2));
        addParam(mpc::boolParam("tremoloOn","Tremolo On",false));
        addParam(mpc::floatParam("flangerRate","Flanger Rate",0.05,5,0.3,"Hz",2));
        addParam(mpc::floatParam("flangerDepth","Flanger Depth",0,1,0,"",2));
        addParam(mpc::floatParam("flangerFeedback","Flanger Feedback",0,1,0,"",2));
        addParam(mpc::boolParam("flangerOn","Flanger On",false));
        addParam(mpc::boolParam("octOn","Octafuzz ON",false));
        addParam(mpc::choiceParam("octMode","Octave Mode",{"Down","Up","Both"},0));
        addParam(mpc::floatParam("octLevel","Octafuzz Level",0,1,0.65,"",2));
        addParam(mpc::boolParam("limiter","Limiter",true));
        addParam(mpc::boolParam("bypass","Bypass",false));
        addParam(mpc::floatParam("irMix","IR Mix",0,1,0.5,"",2));
        addParam(mpc::floatParam("early","Early Reflect",0,1,0.3,"",2));
        addParam(mpc::floatParam("decay","Room Decay",0,1,0.4,"",2));
        for(const auto& item : std::array<std::pair<const char*,const char*>,5>{{{"peakL","Peak L"},{"peakR","Peak R"},{"rmsL","RMS L"},{"rmsR","RMS R"},{"scope","Scope"}}}) { auto m=mpc::floatParam(item.first,item.second,0,1,0,"",3); m.automatable=false; m.telemetry=true; addParam(m); }
        addParam(mpc::choiceParam("roomMode","IR Source",{"User","Factory"},0));
        addParam(mpc::choiceParam("factoryIR","Factory Room",{"Booth","Small Room","Studio","Plate","Hall"},0));
    }
    void prepare(double sr,int) override {
        engine.prepare(sr);engine.clearIR();
        std::array<std::vector<float>,6> kernels;
        kernels[0]=rack::readWav(mpc::contentPath("UserIR.wav"),sr);
        for(int i=0;i<5;++i){const auto& k=JerzyFactoryIR::kernels[i];std::vector<float> raw(k.frames);for(size_t j=0;j<k.count;++j)raw[k.taps[j].position]=float(k.taps[j].amplitude)/32768.f;auto& h=kernels[i+1];h.resize(size_t(std::ceil(raw.size()*sr/48000.)));for(size_t j=0;j<h.size();++j){double x=j*48000./sr;size_t a=std::min(size_t(x),raw.size()-1);float f=float(x-a);h[j]=raw[a]*(1-f)+raw[std::min(a+1,raw.size()-1)]*f;}if(h.size()<kernels[0].size())h.resize(kernels[0].size());for(size_t j=0;j<kernels[0].size();++j)h[j]+=kernels[0][j];}
        room.select(getInt(39)?1+getInt(40):0,get(33));room.prepare(sr,std::move(kernels));
    }
    void reset() override {engine.reset();room.reset();}
    void process(mpc::ProcessContext& ctx) override {
        if(ctx.numFrames<=0||ctx.numOutputs<=0||!ctx.outputs)return;
        FuzzEngine::Parameters p;
        p.gain = 1.0f + (29.0f)*normalized(0,0.1724137931034483f);
        p.feedback = 0.0f + (0.85f)*normalized(1,0.23529411764705885f);
        p.mix = 0.0f + (1.0f)*normalized(2,1.0f);
        p.output = 0.0f + (2.0f)*normalized(3,0.4f);
        p.bias = -1.0f + (2.0f)*normalized(4,0.5f);
        p.tone = 0.0f + (1.0f)*normalized(5,0.5f);
        p.gate = 0.0f + (1.0f)*normalized(6,0.0f);
        p.type = 0.0f + (3.0f)*normalized(7,0.0f);
        p.micDistance = 0.0f + (1.0f)*normalized(8,0.3f);
        p.micPosition = 0.0f + (1.0f)*normalized(9,0.5f);
        p.micMovement = 0.0f + (1.0f)*normalized(10,0.0f);
        p.micSensitivity = 0.0f + (2.0f)*normalized(11,0.5f);
        p.micMode = 0.0f + (1.0f)*normalized(12,0.0f);
        p.resonance = 0.0f + (1.0f)*normalized(13,0.3f);
        p.instability = 0.0f + (1.0f)*normalized(14,0.0f);
        p.filter1Freq = 20.0f + (19980.0f)*normalized(15,0.24924924924924924f);
        p.filter1Res = 0.0f + (1.0f)*normalized(16,0.0f);
        p.filter2Freq = 20.0f + (19980.0f)*normalized(17,0.003003003003003003f);
        p.filter2Res = 0.0f + (1.0f)*normalized(18,0.0f);
        p.tremoloRate = 0.1f + (19.9f)*normalized(19,0.19597989949748745f);
        p.tremoloDepth = 0.0f + (1.0f)*normalized(20,0.0f);
        p.tremoloOn = 0.0f + (1.0f)*normalized(21,0.0f);
        p.flangerRate = 0.05f + (4.95f)*normalized(22,0.050505050505050504f);
        p.flangerDepth = 0.0f + (1.0f)*normalized(23,0.0f);
        p.flangerFeedback = 0.0f + (1.0f)*normalized(24,0.0f);
        p.flangerOn = 0.0f + (1.0f)*normalized(25,0.0f);
        p.octOn = 0.0f + (1.0f)*normalized(26,0.0f);
        p.octMode = 0.0f + (2.0f)*normalized(27,0.0f);
        p.octLevel = 0.0f + (1.0f)*normalized(28,0.65f);
        p.limiter = 0.0f + (1.0f)*normalized(29,1.0f);
        p.bypass = 0.0f + (1.0f)*normalized(30,0.0f);
        p.irMix = 0.0f + (1.0f)*normalized(31,0.5f);
        p.early = 0.0f + (1.0f)*normalized(32,0.3f);
        p.decay = 0.0f + (1.0f)*normalized(33,0.4f);
        room.select(getInt(39)?1+getInt(40):0,p.decay);
        engine.beginBlock();
        float peakL=0,peakR=0; double sumL=0,sumR=0;
        for(int i=0;i<ctx.numFrames;++i){
            float l=ctx.inputs&&ctx.numInputs>0&&ctx.inputs[0]?ctx.inputs[0][i]:0;
            float r=ctx.inputs&&ctx.numInputs>1&&ctx.inputs[1]?ctx.inputs[1][i]:l;
            auto reflected=room.read();std::array<float,2> pickup{};
            engine.process(l,r,p,ctx.numOutputs>1,&reflected,&pickup);
            room.push(pickup);
            peakL=std::max(peakL,std::abs(l));peakR=std::max(peakR,std::abs(r));sumL+=double(l)*l;sumR+=double(r)*r;
            if(i==ctx.numFrames-1)setNormalised(38,std::clamp(.5f+.25f*(l+r),0.f,1.f));
            if(ctx.outputs[0])ctx.outputs[0][i]=l;
            if(ctx.numOutputs>1&&ctx.outputs[1])ctx.outputs[1][i]=r;
        }
        setNormalised(34,peakL);setNormalised(35,peakR);setNormalised(36,float(std::sqrt(sumL/ctx.numFrames)));setNormalised(37,float(std::sqrt(sumR/ctx.numFrames)));
    }
};
MPC_PLUGIN_ENTRY(RackMPC)
