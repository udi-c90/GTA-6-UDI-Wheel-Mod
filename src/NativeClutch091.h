#pragma once
#include <cstdint>
#include <cmath>
#include <algorithm>
namespace udiClutch091 {
// The native slip solver takes the applied clutch capacity and a slip flag.
// Do not force a coupled driveline just because the clutch has begun to bite.
inline float normalized(float engagement) {
    if(!std::isfinite(engagement))return 0.f;
    float x=std::clamp(engagement,0.f,1.f);
    return x<=.005f?0.f:x>=.995f?1.f:x;
}
inline bool slipping(float engagement){return normalized(engagement)<1.f;}
inline bool supportedType(int type){return type>=1&&type<=4;}
inline uint16_t quantize(float engagement){return static_cast<uint16_t>(std::lround(normalized(engagement)*65535.f));}
inline float decode(uint16_t q){return float(q)/65535.f;}
inline bool recent(uint64_t now,uint64_t then,uint64_t age=150){return then&&now>=then&&now-then<=age;}
inline uint64_t stamp(uint32_t epoch,uint64_t tick){return (uint64_t(epoch)<<32)|uint32_t(tick);}
inline bool matchesProof(uint64_t value,uint32_t epoch,uint64_t now,uint32_t age=150) {
    return value&&uint32_t(value>>32)==epoch&&uint32_t(uint32_t(now)-uint32_t(value))<=age;
}
inline bool confirmedOpen(bool ready,bool wantsOpen,uint32_t epoch,uint64_t now,uint64_t began,
                          uint64_t post,uint64_t solve,uint64_t zero) {
    return ready&&wantsOpen&&began&&now>=began&&now-began>=40&&
       matchesProof(post,epoch,now)&&matchesProof(solve,epoch,now)&&matchesProof(zero,epoch,now);
}
inline bool freeRev(bool confirmed,bool neutral,bool manualGear,bool rejected,bool engineRunning,
                    bool parking,float gas){
    return confirmed&&(neutral||manualGear)&&!parking&&!rejected&&engineRunning&&
        std::isfinite(gas)&&gas>=0.f&&gas<=1.f;
}
enum State:int{Off=0,Connecting=1,Ready=2,Conflict=3,Failure=4};
struct Diagnostics {
    int state=Off,type=-1;
    bool active=false,confirmed=false,openConfirmed=false;
    uint64_t openAge=0,postHits=0,flagHits=0,solveHits=0,torqueHits=0,zeroHits=0,resetHits=0,corrected=0;
    float lastPre=-1,lastApplied=-1,lastTorque=0;
};
void publish(bool enabled,uintptr_t base,uintptr_t box,uint32_t ecs,int type,float engagement,uint64_t now);
Diagnostics diagnostics(uint64_t now);
void clear();
void stop();
}
