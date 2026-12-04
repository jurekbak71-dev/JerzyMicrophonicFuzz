#include "../src/room_fft.h"
#include <iostream>
#include <stdexcept>
int main(){
 rack::Room room;
 std::array<std::vector<float>,6> h;
 h[1].resize(4097);h[1][0]=.4f;h[1][129]=.2f;h[1][4096]=.1f;
 room.select(1,1.f);room.prepare(48000,std::move(h));
 // Allow off-thread kernel build, then activate with silent blocks.
 std::this_thread::sleep_for(std::chrono::milliseconds(200));
 for(int i=0;i<8192;++i)room.push({0,0});
 room.reset();
 for(int i=0;i<4608;++i){auto y=room.read();float expected=0;
 if(i==128)expected=.4f;
 if(i==257)expected=.2f*std::exp(-std::log(1000.)*129/480000.);
 if(i==4224)expected=.1f*std::exp(-std::log(1000.)*4096/480000.);
 if(std::abs(y[0]-expected)>1e-4||std::abs(y[1])>1e-5){std::cerr<<i<<" "<<y[0]<<" expected "<<expected<<"\n";return 1;}
 room.push({i==0?1.f:0.f,0});
 }
 std::cout<<"Full tail, partition boundary, 128-sample latency and stereo isolation PASS\n";
}
