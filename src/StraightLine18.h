#pragma once
#include <algorithm>
#include <cmath>

namespace udistraight {
// Preserve a bounded part of the game's original steering property, only when
// its sign agrees with an observed unwanted yaw. No synthetic steering target,
// deadzone, speed-dependent input attenuation or brake/motor command.
inline float smooth(float lo,float hi,float x){
    const float t=std::clamp((x-lo)/(hi-lo),0.f,1.f);return t*t*(3.f-2.f*t);
}
struct Input {
    bool valid=false;
    float speed=0,steer=0,lock=0,yaw=0,beta=0,native=0,brake=0;
};
struct Config {bool enabled=true;float strength=1.f,cap=.06f;};
struct Result {
    float intentYaw=0,residual=0,speedWeight=0,centreWeight=0,slipWeight=0,brakeWeight=0,yawWeight=0,intentWeight=0;
    float target=0,applied=0;
    int reason=0; // 0 off, 1 invalid, 2 outside gate, 3 no corroborating native signal, 4 deliberate turn, 5 active
};
inline Result calculate(const Input& i,const Config& c){
    Result r;
    if(!c.enabled||c.strength<=0||c.cap<=0)return r;
    r.reason=1;
    if(!i.valid||!std::isfinite(i.speed)||!std::isfinite(i.steer)||!std::isfinite(i.lock)||
       !std::isfinite(i.yaw)||!std::isfinite(i.beta)||!std::isfinite(i.native)||!std::isfinite(i.brake)||
       !std::isfinite(c.strength)||!std::isfinite(c.cap)||
       i.speed<0||std::abs(i.steer)>1.01f||i.lock<=.01f||i.lock>=1.571f||
       std::abs(i.yaw)>2.f||std::abs(i.native)>.25f)return r;
    r.speedWeight=smooth(35.f,65.f,i.speed*3.6f);
    r.centreWeight=1.f-smooth(.04f,.18f,std::abs(i.steer));
    r.slipWeight=1.f-smooth(.035f,.10f,std::abs(i.beta)); // roughly 2 to 5.7 degrees
    r.brakeWeight=1.f-smooth(.05f,.25f,i.brake); // no intervention in firm braking
    r.yawWeight=smooth(.008f,.025f,std::abs(i.yaw));
    r.reason=2;
    if(r.speedWeight*r.centreWeight*r.slipWeight*r.brakeWeight*r.yawWeight<=0.f)return r;
    // Observed logs: native property's sign follows body yaw, whereas actual
    // wheel command sign is negative; native value therefore opposes yaw.
    r.reason=3;
    if(std::abs(i.native)<.0005f||i.native*i.yaw<=0.f)return r;
    // Kinematic reference is only a conservative intent gate, not a command.
    // 2.7 m reference WB, 75% of zero-slip yaw: accommodates measured
    // understeer and avoids cancelling an intentional steering manoeuvre.
    r.intentYaw=.75f*i.speed*std::tan(i.steer*i.lock)/2.7f;
    r.residual=i.yaw-r.intentYaw;
    r.reason=4;
    if(r.residual*i.native<=0.f)return r;
    r.intentWeight=std::clamp(std::abs(r.residual)/std::max(std::abs(i.yaw),.025f),0.f,1.f);
    const float allowed=std::min(std::abs(i.native),std::clamp(c.cap,0.f,.12f));
    r.target=std::copysign(allowed*std::clamp(c.strength,0.f,1.f)*r.speedWeight*r.centreWeight*r.slipWeight*r.brakeWeight*r.yawWeight*r.intentWeight,i.native);
    if(std::abs(r.target)<.0001f){r.target=0;return r;}
    r.reason=5;return r;
}
struct Filter {
    float applied=0;
    void reset(){applied=0;}
    Result step(const Input& i,const Config& c,float dt){
        auto r=calculate(i,c);
        if(!std::isfinite(dt)||dt<=0||dt>.15f){reset();return r;}
        // Immediate release when the gate closes, magnitude decreases or
        // direction changes. Rise gently (35 ms) to avoid injecting a pulse.
        if(r.target==0.f){reset();return r;}
        if(applied*r.target<=0.f)applied=0;
        if(std::abs(applied)>std::abs(r.target))applied=r.target;
        else applied+=(r.target-applied)*(1.f-std::exp(-dt/.035f));
        r.applied=applied;
        return r;
    }
};
inline float command(float driverBias,float correction){
    if(!std::isfinite(driverBias)||!std::isfinite(correction))return 0.f;
    return std::clamp(driverBias+correction,-1.f,1.f);
}
}

