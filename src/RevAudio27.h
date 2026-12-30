#pragma once
#include <cstdint>
#include <cmath>
#include <algorithm>
#include "TransmissionLogic.h"

namespace udiAudio27 {
// This has no access to the physics engine, gearbox, or the pedal API.
// Values in [0,1] represent the requested load for the vehicle's audio snapshot only.
constexpr uint64_t maxAgeMs=120;
inline float eligible(bool enabled,bool armed,bool verified,bool applied,bool engineRunning,
                      const uditrans::Command& cmd,float speed,float pedal,float redline){
    if(!enabled||!armed||!verified||!applied||!engineRunning||
       cmd.selection!=uditrans::Neutral||cmd.gear!=0||cmd.rejected||!cmd.ownClutch||
       !std::isfinite(cmd.rev)||cmd.rev<0||!std::isfinite(redline)||redline<=1000||
       cmd.rev>redline||!std::isfinite(speed)||speed<0||speed>=.35f||
       !std::isfinite(pedal)||pedal<=.025f||pedal>1.f)return 0.f;
    return pedal;
}
inline uint64_t pack(uint32_t owner,float load){
    if(!owner||!std::isfinite(load)||load<=0.f||load>1.f)return 0;
    return (uint64_t(owner)<<32)|uint64_t(std::lround(load*65535.f));
}
inline float value(uint64_t request,uint32_t owner,uint64_t time,uint64_t now){
    if(!request||!owner||uint32_t(request>>32)!=owner||!time||now<time||now-time>maxAgeMs)return 0.f;
    return float(request&0xffffu)/65535.f;
}
inline float audioLoad(float stock,float requested){
    // A native value outside the documented normalized envelope is left intact.
    if(!std::isfinite(stock)||stock<0.f||stock>1.f||!std::isfinite(requested)||requested<=0.f||requested>1.f)return stock;
    return std::max(stock,requested);
}
enum State:int {Off=0,Connecting=1,Ready=2,Conflict=3,Failure=4};
struct Diagnostics {int state;uint64_t first,second,changed;float before,after;};
void tick(bool enabled,uintptr_t gameBase,uint32_t owner,float load,uint64_t now);
void clear();
void stop();
Diagnostics diagnostics();
const char* status();
}
