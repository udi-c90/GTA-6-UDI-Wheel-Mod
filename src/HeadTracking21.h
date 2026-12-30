#pragma once
#include <windows.h>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <cstring>
// Read ONLY the public FreeTrack pose prefix (FT_SharedMem, FT_Mutext).
// No game-id registration, DLL substitution, UDP listener, or tracker configuration writes.
namespace udihead {
constexpr float deg=57.29577951308232f;
struct Packet {uint32_t id;int32_t width,height;float yaw,pitch,roll,x,y,z;};
static_assert(sizeof(Packet)==36&&offsetof(Packet,yaw)==12&&offsetof(Packet,x)==24);
struct Pose {float yaw=0,pitch=0,roll=0,x=0,y=0,z=0;}; // left/up, degrees; right/up/forward, metres
struct Config {
    float rotation=1.f,translation=1.f,smoothingMs=50.f;
    bool invertYaw=false,invertPitch=false,invertRoll=false,invertX=false,invertY=false,invertZ=false;
};
inline bool valid(const Packet& p){
    for(float a:{p.yaw,p.pitch,p.roll})if(!std::isfinite(a)||std::abs(a)>6.4f)return false;
    for(float a:{p.x,p.y,p.z})if(!std::isfinite(a)||std::abs(a)>5000.f)return false;
    return true;
}
inline Pose decode(const Packet& p,const Config& c){
    if(!valid(p))return {};
    const auto rot=[&](float v,float limit,bool inv){return std::clamp(v*c.rotation*(inv?-1.f:1.f),-limit,limit);};
    const auto pos=[&](float v,bool inv){return std::clamp(v*.001f*c.translation*(inv?-1.f:1.f),-.25f,.25f);};
    // OpenTrack's FreeTrack writer negates its yaw/pitch and converts deg->rad, cm->mm.
    // Camera yaw is positive left; pitch is positive up. Axis inversions are exposed.
    return {rot(p.yaw*deg,175.f,c.invertYaw),rot(-p.pitch*deg,70.f,c.invertPitch),rot(p.roll*deg,45.f,c.invertRoll),pos(p.x,c.invertX),pos(p.y,c.invertY),pos(p.z,c.invertZ)};
}
inline Pose approach(Pose a,Pose b,float dt,float ms){
    const float k=ms<=0?1.f:1.f-std::exp(-std::clamp(dt,0.f,.1f)/(ms*.001f));
    a.yaw+=(b.yaw-a.yaw)*k;a.pitch+=(b.pitch-a.pitch)*k;a.roll+=(b.roll-a.roll)*k;
    a.x+=(b.x-a.x)*k;a.y+=(b.y-a.y)*k;a.z+=(b.z-a.z)*k;return a;
}
struct Freshness {
    bool baseline=false,seen=false;uint32_t id=0;uint64_t last=0;
    void reset(){baseline=seen=false;id=0;last=0;}
    bool accept(const Packet& p,uint64_t now){
        if(!valid(p))return false;
        if(!baseline){baseline=true;id=p.id;return false;}
        if(p.id==id)return false;
        id=p.id;last=now;seen=true;return true;
    }
    bool live(uint64_t now) const {return seen&&now>=last&&now-last<=750;}
};
struct Reader {
    HANDLE mapping=nullptr,mutex=nullptr;const void* view=nullptr;
    Freshness fresh{};Packet packet{};Pose pose{};
    uint64_t retryAt=0,lastTick=0,openedAt=0,frames=0;
    int state=0; // 0 off, 1 waiting, 2 live, 3 stale
    const char* status()const {switch(state){case 0:return "OFF";case 1:return "Waiting for OpenTrack / FreeTrack";case 2:return "LIVE - FreeTrack detected";default:return "Signal stale - returning to centre";}}
    void close(){
        if(view)UnmapViewOfFile(view);
        if(mutex)CloseHandle(mutex);
        if(mapping)CloseHandle(mapping);
        view=nullptr;mutex=mapping=nullptr;fresh.reset();packet={};openedAt=0;
    }
    bool connect(uint64_t now){
        if(view)return true;
        if(now<retryAt)return false;
        retryAt=now+500;
        mapping=OpenFileMappingW(FILE_MAP_READ,FALSE,L"FT_SharedMem");
        if(!mapping)return false;
        mutex=OpenMutexW(SYNCHRONIZE|MUTEX_MODIFY_STATE,FALSE,L"FT_Mutext");
        if(mutex)view=MapViewOfFile(mapping,FILE_MAP_READ,0,0,sizeof(Packet));
        if(!view){close();return false;}
        openedAt=now;return true;
    }
    void update(bool enabled,uint64_t now,const Config& config){
        if(!enabled){if(view||mapping)close();pose={};state=0;lastTick=0;retryAt=0;return;}
        const float dt=lastTick?float(now-lastTick)*.001f:.016f;lastTick=now;
        if(connect(now)){
            const DWORD result=WaitForSingleObject(mutex,0); // never stall driving thread
            if(result==WAIT_OBJECT_0||result==WAIT_ABANDONED){
                Packet p{};std::memcpy(&p,view,sizeof p);ReleaseMutex(mutex);
                if(fresh.accept(p,now)){packet=p;++frames;}
            }
            if(fresh.live(now))state=2;
            else{
                state=fresh.seen?3:1;
                // Drop our handles to let a stopped writer's mapping disappear; reconnect automatically.
                const uint64_t ageFrom=fresh.seen?fresh.last:openedAt;
                if(now>=ageFrom&&now-ageFrom>2500){close();retryAt=now+500;}
            }
        }else state=1;
        Pose target=state==2?decode(packet,config):Pose{};
        pose=approach(pose,target,dt,state==2?config.smoothingMs:120.f);
        if(state!=2&&std::abs(pose.yaw)+std::abs(pose.pitch)+std::abs(pose.roll)+std::abs(pose.x)+std::abs(pose.y)+std::abs(pose.z)<.001f)pose={};
    }
};
}
