#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <vector>
#include <atomic>
#include <thread>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
namespace rack {
class Room {
public:
 static constexpr unsigned Q=128,N=256;
 using C=std::complex<float>;
 using Spectrum=std::array<C,N>;
 using Frame=std::array<float,2>;
 using Block=std::array<std::array<float,Q>,2>;
 struct Kernel {std::vector<Spectrum> h;};
private:
 struct Slot {Kernel k; std::atomic<int> owner{0};};
 std::array<Slot,3> slots;
 std::atomic<int> pending{-1},requested{0},applied{-1};
 std::atomic<float> decay{.4f};
 std::atomic<bool> stop{false};
 std::thread worker;
 std::array<std::vector<Spectrum>,2> history;
 std::array<C,N/2> roots{};
 std::array<std::vector<float>,6> source;
 Block input{},fallback{},out{},oldOut{},overlap{},oldOverlap{};
 unsigned cursor=0,head=0,capacity=1;
 int active=-1,previous=-1;
 float fade=1; double rate=44100;
 static constexpr double pi=3.14159265358979323846;
 void fft(Spectrum& x,bool inv) const noexcept {
   for(unsigned i=1,j=0;i<N;++i){unsigned b=N>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j)std::swap(x[i],x[j]);}
   for(unsigned len=2;len<=N;len*=2)for(unsigned a=0;a<N;a+=len)for(unsigned j=0;j<len/2;++j){
      C w=roots[j*N/len];if(inv)w=std::conj(w);C u=x[a+j],v=x[a+j+len/2]*w;x[a+j]=u+v;x[a+j+len/2]=u-v;
   }
   if(inv)for(auto& v:x)v/=float(N);
 }
 Kernel build(int mode,float d) const {
   Kernel k;if(mode<0||mode>5)return k;
   const auto& src=source[mode];if(src.empty())return k;
   std::vector<float> h(src.size()); double norm=0;
   const double t60=.1+9.9*d;
   for(size_t i=0;i<h.size();++i){h[i]=src[i]*float(std::exp(-std::log(1000.)*i/(rate*t60)));norm+=std::abs(h[i]);}
   k.h.resize((h.size()+Q-1)/Q);
   for(size_t j=0;j<k.h.size();++j){auto& a=k.h[j];a={};for(unsigned i=0;i<Q&&j*Q+i<h.size();++i)a[i]=h[j*Q+i]/float(std::max(1.,norm));fft(a,false);}
   return k;
 }
 void render(int slot,Block& result,Block& tail) noexcept {
   if(slot<0||slots[slot].k.h.empty()){result=fallback;tail={};return;}
   const auto& h=slots[slot].k.h;
   for(unsigned c=0;c<2;++c){Spectrum y{};for(unsigned p=0;p<h.size();++p){
     const auto& x=history[c][(head+capacity-p)%capacity];
     for(unsigned b=0;b<N;++b)y[b]+=x[b]*h[p][b];
   }fft(y,true);for(unsigned i=0;i<Q;++i){result[c][i]=y[i].real()+tail[c][i];tail[c][i]=y[i+Q].real();}}
 }
 void loop(){
   int last=-1;float lastD=-1;
   while(!stop.load()){
     int m=requested.load();float d=decay.load();
     if((m!=last||std::abs(d-lastD)>.01f)&&pending.load()<0){
       for(int i=0;i<3;++i){int v=0;if(!slots[i].owner.compare_exchange_strong(v,1))continue;
         slots[i].k=build(m,d);slots[i].owner.store(2);pending.store(i);last=m;lastD=d;applied.store(m);break;
       }
     }
     std::this_thread::sleep_for(std::chrono::milliseconds(25));
   }
 }
public:
 ~Room(){shutdown();}
 void shutdown(){stop.store(true);if(worker.joinable())worker.join();}
 // Inputs already resampled to host rate; no file IO or allocation in audio.
 void prepare(double sr,std::array<std::vector<float>,6> kernels){
   shutdown();rate=sr;source=std::move(kernels);capacity=1;
   for(auto& h:source)capacity=std::max(capacity,unsigned((h.size()+Q-1)/Q));
   for(auto& h:history)h.assign(capacity,Spectrum{});
   for(unsigned i=0;i<N/2;++i)roots[i]=std::polar(1.f,float(-2*pi*i/N));
   for(auto& s:slots){s.k.h.clear();s.owner.store(0);}
   active=previous=-1;pending.store(-1);applied.store(-1);reset();stop.store(false);worker=std::thread([this]{loop();});
 }
 void reset() noexcept {for(auto& h:history)for(auto& x:h)x={};input={};fallback={};out={};oldOut={};overlap={};oldOverlap={};cursor=head=0;}
 void select(int m,float d) noexcept {requested.store(std::clamp(m,0,5));decay.store(std::clamp(d,0.f,1.f));}
 Frame read() const noexcept {Frame r{};for(unsigned c=0;c<2;++c)r[c]=previous>=0?oldOut[c][cursor]+(out[c][cursor]-oldOut[c][cursor])*fade:out[c][cursor];return r;}
 void push(Frame x) noexcept {
   for(unsigned c=0;c<2;++c)input[c][cursor]=x[c];
   fade=std::min(1.f,fade+float(1/(rate*.05)));
   if(++cursor<Q)return;cursor=0;fallback=input;
   for(unsigned c=0;c<2;++c){auto& a=history[c][head];a={};for(unsigned i=0;i<Q;++i)a[i]=input[c][i];fft(a,false);}
   if(previous>=0&&fade>=1){slots[previous].owner.store(0);previous=-1;}
   if(previous<0){int next=pending.load(std::memory_order_acquire);if(next>=0){
     previous=active;oldOverlap=overlap;active=next;slots[active].owner.store(3);pending.store(-1,std::memory_order_release);overlap={};fade=previous>=0?0:1;
     // Reconstruct previous block overlap for the newly selected kernel.
     unsigned saved=head;head=(head+capacity-1)%capacity;Block ignored{};render(active,ignored,overlap);head=saved;
   }}
   render(active,out,overlap);if(previous>=0)render(previous,oldOut,oldOverlap);
   head=(head+1)%capacity;
 }
};
// Strict PCM16 mono/stereo WAV reader. Bounded input; no truncation.
inline std::vector<float> readWav(const std::string& path,double rate){
 std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)return {};auto n=f.tellg();if(n<44||n>25000000)return {};
 std::vector<unsigned char>b(static_cast<size_t>(n));f.seekg(0);if(!f.read(reinterpret_cast<char*>(b.data()),n))return {};
 auto u16=[&](size_t i){return unsigned(b[i])|(unsigned(b[i+1])<<8);};
 auto u32=[&](size_t i){return uint32_t(u16(i))|(uint32_t(u16(i+2))<<16);};
 if(std::memcmp(b.data(),"RIFF",4)||std::memcmp(b.data()+8,"WAVE",4))return {};
 unsigned ch=0,sr=0,bits=0,fmt=0;size_t pos=0,count=0;
 for(size_t i=12;i+8<=b.size();){size_t len=u32(i+4),start=i+8;if(len>b.size()-start)return {};
 if(!std::memcmp(b.data()+i,"fmt ",4)&&len>=16){fmt=u16(start);ch=u16(start+2);sr=u32(start+4);bits=u16(start+14);}
 if(!std::memcmp(b.data()+i,"data",4)){pos=start;count=len;}
 i=start+len+(len&1);}
 if(fmt!=1||bits!=16||ch<1||ch>2||sr<8000||sr>384000||!count||count%(ch*2))return {};
 size_t frames=count/(ch*2);if(double(frames)/sr>8)return {};
 std::vector<float> out(size_t(std::ceil(frames*rate/sr)));double norm=0;
 auto sample=[&](size_t i){float s=0;for(unsigned c=0;c<ch;++c){unsigned v=u16(pos+(i*ch+c)*2);s+=float(v>=32768?int(v)-65536:int(v))/32768.f;}return s/ch;};
 for(size_t i=0;i<out.size();++i){double x=i*double(sr)/rate;size_t j=std::min(size_t(x),frames-1);float a=float(x-j);out[i]=sample(j)*(1-a)+sample(std::min(j+1,frames-1))*a;norm+=std::abs(out[i]);}
 if(norm<1e-10)return {};for(auto& v:out)v/=float(std::max(1.,norm));return out;
}
}
