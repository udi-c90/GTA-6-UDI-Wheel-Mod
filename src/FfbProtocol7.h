#pragma once
#include "Paths31.h"
#include <windows.h>
#include <cstdint>
#include <cmath>
#include <algorithm>
namespace ffb {
constexpr const wchar_t* path=udipath31::ffbPacket;
constexpr uint32_t magic=0x38424646;
constexpr float cap=1.f,calCap=.12f;
struct Packet {
    uint32_t tag=magic,version=5,bytes=144,gamePid=0,readerPid=0,active=0,invert=0,reserved=0;
    uint64_t tick=0,seq=0;
    float sat=0,damp=0,road=0,slip=0,impact=0,engine=0,brake=0,master=0,rpm=0,minForce=0,park=0,motorLimit=.75f,counter=0,counterRelief=0;
    float curbs=0,absVib=0,friction=0,inertia=0,smoothingMs=0,responseGamma=.64f,fxGain=1,slewRate=3,softStop=0;
    uint32_t simulation=0;
};
static_assert(sizeof(Packet)==144);
inline bool unit(float x){return std::isfinite(x)&&x>=0&&x<=1;}
inline bool signedUnit(float x){return std::isfinite(x)&&std::abs(x)<=1;}
inline bool valid(const Packet& p){
    return p.tag==magic&&p.version==5&&p.bytes==sizeof p&&p.seq&&p.active<=1&&p.invert<=1&&p.reserved<=1&&
        signedUnit(p.sat)&&signedUnit(p.counter)&&unit(p.counterRelief)&&unit(p.damp)&&signedUnit(p.road)&&unit(p.slip)&&unit(p.impact)&&
        unit(p.engine)&&unit(p.brake)&&unit(p.master)&&std::isfinite(p.rpm)&&p.rpm>=0&&p.rpm<=15000&&
        unit(p.curbs)&&unit(p.absVib)&&unit(p.friction)&&unit(p.inertia)&&signedUnit(p.softStop)&&unit(p.fxGain)&&
        std::isfinite(p.smoothingMs)&&p.smoothingMs>=0&&p.smoothingMs<=100&&std::isfinite(p.responseGamma)&&p.responseGamma>=.5f&&p.responseGamma<=2.f&&
        std::isfinite(p.slewRate)&&p.slewRate>=1.f&&p.slewRate<=8.f&&p.simulation<=1&&unit(p.minForce)&&p.minForce<=calCap&&unit(p.park)&&std::isfinite(p.motorLimit)&&p.motorLimit>=.15f&&p.motorLimit<=cap;
}
inline bool fresh(const Packet& p,uint64_t now,DWORD pid){
    return valid(p)&&p.active&&p.gamePid&&p.readerPid==pid&&p.tick<=now&&now-p.tick<=120;
}
struct Slot{Packet p;uint64_t hash;};
static_assert(sizeof(Slot)==152);
inline uint64_t digest(const Packet& p){
    uint64_t h=14695981039346656037ull;
    for(size_t i=0;i<sizeof p;++i){h^=reinterpret_cast<const unsigned char*>(&p)[i];h*=1099511628211ull;}
    return h;
}
inline HANDLE open(bool writer){
    return CreateFileW(path,writer?GENERIC_WRITE:GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
        nullptr,writer?OPEN_ALWAYS:OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
}
inline bool write(HANDLE h,const Packet& p){
    Slot s{p,digest(p)};LARGE_INTEGER at{};at.QuadPart=(p.seq&1)*sizeof s;DWORD n=0;
    return SetFilePointerEx(h,at,nullptr,FILE_BEGIN)&&WriteFile(h,&s,sizeof s,&n,nullptr)&&n==sizeof s;
}
inline bool read(HANDLE h,Packet& p){
    Slot s[2]{};LARGE_INTEGER at{};DWORD n=0;
    if(!SetFilePointerEx(h,at,nullptr,FILE_BEGIN)||!ReadFile(h,s,sizeof s,&n,nullptr))return false;
    bool ok=false;
    for(unsigned i=0;i<2;++i)if(n>=(i+1)*sizeof(Slot)&&valid(s[i].p)&&s[i].hash==digest(s[i].p)){
        const auto& q=s[i].p;if(!ok||q.tick>p.tick||(q.tick==p.tick&&q.seq>p.seq)){p=q;ok=true;}
    }
    return ok;
}
// Reader-to-plugin telemetry only; never used to generate a force or drive.
constexpr const wchar_t* statusPath=udipath31::ffbStatus;
struct MotorStatus {
    uint32_t tag=0x53544646,bytes=48,gamePid=0,readerPid=0;
    uint64_t tick=0,seq=0;
    float output=0,target=0,limit=0;
    uint32_t clipping=0;
};
static_assert(sizeof(MotorStatus)==48);
struct StatusSlot{MotorStatus s;uint64_t hash;};
static_assert(sizeof(StatusSlot)==56);
inline uint64_t statusHash(const MotorStatus& s){
    uint64_t h=14695981039346656037ull;
    for(size_t k=0;k<sizeof s;k++){h^=reinterpret_cast<const unsigned char*>(&s)[k];h*=1099511628211ull;}
    return h;
}
inline bool validStatus(const MotorStatus& s){
    return s.tag==0x53544646&&s.bytes==sizeof(s)&&s.gamePid&&s.readerPid&&s.seq&&s.tick&&signedUnit(s.output)&&signedUnit(s.target)&&unit(s.limit)&&s.clipping<=1;
}
inline HANDLE openStatus(bool writer){
    return CreateFileW(statusPath,writer?GENERIC_WRITE:GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,writer?OPEN_ALWAYS:OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
}
inline bool writeStatus(HANDLE h,const MotorStatus& s){
    StatusSlot x{s,statusHash(s)};LARGE_INTEGER at{};at.QuadPart=(s.seq&1)*sizeof x;DWORD n=0;
    return SetFilePointerEx(h,at,nullptr,FILE_BEGIN)&&WriteFile(h,&x,sizeof x,&n,nullptr)&&n==sizeof x;
}
inline bool readStatus(HANDLE h,MotorStatus& s,uint64_t now,DWORD game,DWORD reader){
    StatusSlot x[2]{};LARGE_INTEGER at{};DWORD n=0;bool ok=false;
    if(!SetFilePointerEx(h,at,nullptr,FILE_BEGIN)||!ReadFile(h,x,sizeof x,&n,nullptr))return false;
    for(unsigned k=0;k<2;k++){
        if(n<(k+1)*sizeof(StatusSlot)||!validStatus(x[k].s)||x[k].hash!=statusHash(x[k].s))continue;
        const auto& q=x[k].s;
        if(q.gamePid!=game||q.readerPid!=reader||q.tick>now||now-q.tick>180)continue;
        if(!ok||q.tick>s.tick||(q.tick==s.tick&&q.seq>s.seq)){s=q;ok=true;}
    }
    return ok;
}
inline float clamp(float x){return std::clamp(x,-1.f,1.f);}
inline float u(float x){return std::clamp(x,0.f,1.f);}
inline float softMinimum(float normalized,float limit,float minimum,float gamma=.64f){
    float a=std::pow(std::abs(clamp(normalized)),gamma);
    if(a<=.007f||limit<=0)return 0;
    float m=std::min(minimum,limit);
    // Continuous engagement: no fixed motor kick at centre and no excess at low Master.
    float blend=u((a-.007f)/.075f);blend=blend*blend*(3.f-2.f*blend);
    return std::copysign(std::min(limit,(limit-m)*a+m*blend),normalized);
}
struct MixResult{float output=0,primary=0,detail=0,raw=0;bool clipping=false;};
inline MixResult mixDetailed(const Packet& p,float velocity,float acceleration,float time){
    MixResult m{};
    if(!valid(p)||!p.active||!std::isfinite(velocity)||!std::isfinite(acceleration)||!std::isfinite(time))return m;
    const float sign=p.invert?-1.f:1.f;
    constexpr float tau=6.28318530718f;
    const float limit=p.master*p.motorLimit;
    const float relief=p.counterRelief*(p.counter*velocity>=0.f?1.f:.50f);
    const float effectiveDamp=p.damp*std::max(.15f,1.f-relief);
    float base=p.sat+p.counter-std::clamp(velocity,-2.f,2.f)*effectiveDamp*.58f-
        p.park*std::clamp(velocity*2.5f,-1.f,1.f);
    float fx=p.road+
        p.slip*.50f*std::sin(tau*11.f*time)+p.impact*.55f*std::sin(tau*8.f*time)+
        p.engine*.30f*std::sin(tau*(7.f+std::clamp(p.rpm/1400.f,0.f,5.f))*time)+
        p.brake*.40f*std::sin(tau*13.f*time);
    if(p.simulation){
        base+=p.softStop-p.friction*.24f*std::tanh(velocity*4.f)-p.inertia*.30f*std::clamp(acceleration/15.f,-1.f,1.f);
        fx+=p.curbs*.60f*std::sin(tau*15.f*time)+p.absVib*.50f*std::sin(tau*18.f*time);
        fx=std::clamp(fx*p.fxGain,-.28f,.28f);
        // Detail cannot reverse a meaningful steering force. Preserve headroom
        // for tyre alignment and let vibrations be felt around the main signal.
        if(std::abs(base)>.025f&&base*fx<0.f)fx=std::copysign(std::min(std::abs(fx),.65f*std::abs(base)),fx);
        m.primary=base;m.detail=fx;m.raw=base+fx;m.clipping=std::abs(m.raw)>1.f;
        m.output=softMinimum(m.raw,limit,p.minForce,p.responseGamma)*sign;
    }else{
        m.primary=base;m.detail=fx;m.raw=base+fx;
        float uncapped=softMinimum(base,limit,p.minForce)+fx*limit;
        m.clipping=std::abs(uncapped)>limit||std::abs(base)>1.f;
        m.output=std::clamp(uncapped,-limit,limit)*sign;
    }
    return m;
}
inline float mix(const Packet& p,float velocity,float time){return mixDetailed(p,velocity,0,time).output;}
}
