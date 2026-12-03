#include "../src/fuzz_core.h"
#include <vector>
#include <iostream>
#include <stdexcept>
using namespace jerzy_mpc;
void check(bool v,const char* s){if(!v)throw std::runtime_error(s);}
int main()try{
    constexpr int n=8192;
    std::vector<float> l(n),r(n),a(n),b(n),ref(n);
    for(int i=0;i<n;++i){l[i]=.31f*std::sin(i*.027f);r[i]=-.17f*std::sin(i*.053f);}
    for(float gain:{1.f,6.f,30.f})for(float feedback:{0.f,.2f,.85f})for(float mix:{0.f,.5f,1.f})for(float output:{0.f,.8f,2.f}){
        FuzzSettings p{gain,feedback,mix,output};
        for(int block:{1,32,127,512,n}){
            FuzzCore e;
            for(int i=0;i<n;i+=block){
                const float* in[]={l.data()+i,r.data()+i};
                float* out[]={a.data()+i,b.data()+i};
                e.process(in,out,2,std::min(block,n-i),p);
            }
            for(int ch=0;ch<2;++ch){
                const auto& input=ch?r:l;const auto& result=ch?b:a;
                float previous=0.f;
                for(int i=0;i<n;++i){
                    const float dry=input[i];
                    const float wet=std::tanh(gain*(dry+feedback*previous));
                    previous=wet;
                    const float expected=output*((1.f-mix)*dry+mix*wet);
                    check(std::isfinite(result[i])&&result[i]==expected,"source equation mismatch");
                }
            }
        }
    }
    FuzzCore e;std::vector<float> zero(n),x=l,y=r;
    const float* in[]={l.data(),zero.data()};float* out[]={a.data(),b.data()};
    e.process(in,out,2,n,{});
    check(std::all_of(b.begin(),b.end(),[](float v){return v==0.f;}),"stereo crosstalk");
    e.reset();const float* both[]={l.data(),r.data()};e.process(both,out,2,n,{});
    e.reset();const float* sameIn[]={x.data(),y.data()};float* sameOut[]={x.data(),y.data()};
    e.process(sameIn,sameOut,2,n,{});
    check(x==a&&y==b,"in-place mismatch");
    e.reset();const float* silent[]={zero.data(),zero.data()};e.process(silent,out,2,n,{});
    check(a==zero&&b==zero,"reset failed");
    std::cout<<"405 parameter/block scenarios; exact source equation, stereo isolation, reset and in-place PASS\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
