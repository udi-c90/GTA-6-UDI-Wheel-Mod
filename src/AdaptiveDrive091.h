#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace udi091 {
inline float u(float x){return std::clamp(x,0.f,1.f);}
inline float smooth(float x){x=u(x);return x*x*(3.f-2.f*x);}
constexpr float deg=.017453292519943295f;
struct Geometry {
    float estimatedDrift=0.f,evidence=0.f;
    bool driftIdentified=false;
    float lock=35.f*deg;
    int source=0; // 1 native; 2 regular fallback; 3 adaptive drift estimate
    void reset(){*this=Geometry{};}
    float step(bool nativeOK,float nativeLock,bool adaptive,float baseDeg,float driftDeg,
               bool motion,float forward,float side,float speed,float dt){
        baseDeg=std::clamp(baseDeg,10.f,85.f);driftDeg=std::clamp(driftDeg,baseDeg,85.f);
        if(nativeOK&&std::isfinite(nativeLock)&&nativeLock>.01f&&nativeLock<1.571f){
            estimatedDrift=0;evidence=0;driftIdentified=false;lock=nativeLock;source=1;return lock;
        }
        float goal=0;
        if(adaptive&&motion&&std::isfinite(forward)&&std::isfinite(side)&&std::isfinite(speed)&&forward>.35f&&speed>2.f){
            const float beta=std::abs(std::atan2(side,std::max(forward,.75f)));
            goal=smooth((beta-12.f*deg)/(28.f*deg))*smooth((speed-2.f)/3.f);
        }
        // A rack does not change lock with sideslip. Learn a wide-lock fallback
        // only after sustained high-angle motion, and retain it on this vehicle
        // until native geometry becomes available or the driver changes car.
        dt=std::clamp(dt,0.f,.15f);
        if(!adaptive){estimatedDrift=0;evidence=0;driftIdentified=false;}
        else {
            if(goal>.65f)evidence=std::min(.6f,evidence+dt);
            else if(!driftIdentified)evidence=std::max(0.f,evidence-dt*2.f);
            if(evidence>=.30f)driftIdentified=true;
            const float target=driftIdentified?1.f:0.f;
            estimatedDrift+=(target-estimatedDrift)*u(dt*6.f);
        }
        lock=(baseDeg+(driftDeg-baseDeg)*estimatedDrift)*deg;
        source=estimatedDrift>.03f?3:2;
        return lock;
    }
};
struct DriftResult{float weight=0,before=0,after=0;};
// Operates on the post-multiplier wheel force, in the calibrated physical axis.
// Ordinary driving and useful inward torque are untouched. Countersteer remains
// strong near centre; excessive outward torque fades at large lock angles.
inline DriftResult driftGuard(float physical,float over,float beta,float gain,float& sat,float& counter,float& relief,float& fx){
    DriftResult r{};
    if(!std::isfinite(physical)||!std::isfinite(over)||!std::isfinite(beta))return r;
    const float x=std::abs(physical),sgn=physical<0?-1.f:1.f;
    r.before=(sat+counter)*sgn;r.after=r.before;
    if(x<=.40f||r.before<=0.f)return r;
    const float slide=smooth((std::max(over,smooth((std::abs(beta)-15.f*deg)/(25.f*deg)))-.15f)/.65f);
    const float travel=smooth((x-.40f)/.52f);
    r.weight=u(gain)*slide*travel;
    if(r.weight<=0)return r;
    // At full lock there must be no net outward steering force. A small inward
    // release term helps leave the stop, but only on a genuine high-slip event.
    const float release=.075f*u(gain)*slide*smooth((x-.88f)/.12f);
    const float target=r.before*(1.f-r.weight)-release;
    float reduction=std::max(0.f,r.before-target);
    const float trim=std::min(reduction,std::max(0.f,counter*sgn));
    counter-=sgn*trim;reduction-=trim;
    sat=std::clamp(sat-sgn*reduction,-1.f,1.f);
    relief*=1.f-.65f*r.weight;
    fx*=1.f-.45f*r.weight;
    r.after=(sat+counter)*sgn;
    return r;
}
inline bool preserveWideLock(bool adaptive,bool valid,float stock){return adaptive&&valid&&std::isfinite(stock)&&stock>=48.f*deg&&stock<1.571f;}
inline bool openObserved(float a,float b,unsigned flag){
    return flag==1&&std::isfinite(a)&&std::isfinite(b)&&std::abs(a)<=.015f&&std::abs(b)<=.015f;
}
struct RevGuard {
    uint64_t since=0,last=0;
    bool open=false,allowed=false;
    void reset(){*this=RevGuard{};}
    // An observed open clutch is not proof of isolation throughout a physics
    // tick. Keep physical RPM writes out of a rolling/unbraked driveline.
    bool update(uint64_t now,bool requestedOpen,float a,float b,unsigned flag,float speed,float brake){
        open=requestedOpen&&openObserved(a,b,flag);
        if(!open||!last||now<last||now-last>150)since=0;
        if(open&&!since)since=now;
        last=now;
        allowed=open&&since&&now>=since&&now-since>=220&&std::isfinite(speed)&&speed>=0&&speed<.20f&&std::isfinite(brake)&&brake>=.20f;
        return allowed;
    }
    uint64_t verifiedMs(uint64_t now) const {return open&&since&&now>=since?now-since:0;}
};
struct ClutchAssist {
    float mismatch=0,scale=1;
    uint64_t last=0;
    void reset(){*this=ClutchAssist{};}
    float update(uint64_t now,bool manualGear,float desired,float actualA,float actualB,float strength){
        if(!manualGear||!std::isfinite(desired)||!std::isfinite(actualA)||!std::isfinite(actualB)||desired>=.995f){reset();return 1;}
        desired=u(desired);
        float dt=last&&now>=last?std::clamp(float(now-last)*.001f,.001f,.15f):.016f;
        last=now;
        const float actual=u(std::max(actualA,actualB));
        const float goal=smooth((actual-desired-.04f)/.20f);
        mismatch+=(goal-mismatch)*u(dt*(goal>mismatch?32.f:5.f));
        // No artificial propulsion: this only attenuates user-requested gas.
        // It is an approximation when the native clutch is re-coupled.
        scale=1.f-u(strength)*u(mismatch)*(1.f-desired);
        return scale;
    }
};
}
