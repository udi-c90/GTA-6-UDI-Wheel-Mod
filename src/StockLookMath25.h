#pragma once
#include <algorithm>
#include <cmath>
namespace stockhead25 {
constexpr float deg=57.29577951308232f;
constexpr float polarity=-1.f;
inline float clampDt(float dt){return std::clamp(dt,.006f,.080f);}
inline float wrap(float x){return std::remainder(x,360.f);}
inline float smooth(float old,float next,float dt,float seconds){
    return seconds<=0.f?next:old+(next-old)*(1.f-std::exp(-clampDt(dt)/seconds));
}
inline bool valid(float yaw,float pitch){
    return std::isfinite(yaw)&&std::isfinite(pitch)&&std::abs(yaw)<=3.20f&&std::abs(pitch)<=1.58f;
}
inline float degrees(float radians){return radians*deg;}
inline bool jump(float previousYaw,float previousPitch,float yaw,float pitch,float dt){
    // Normal stock look cannot rotate dozens of degrees in one game frame.
    // A view change / leave animation may, so release input instead of chasing it.
    const float limit=18.f+300.f*clampDt(dt);
    return std::abs(wrap(yaw-previousYaw))>limit||std::abs(pitch-previousPitch)>limit;
}
struct PoseFilter {
    float yaw=0,pitch=0;
    bool seeded=false;
    void reset(){*this={};}
    void step(float y,float p,float dt,float ms){
        if(!std::isfinite(y)||!std::isfinite(p))return;
        if(!seeded){yaw=y;pitch=p;seeded=true;return;}
        yaw=smooth(yaw,y,dt,ms*.001f);pitch=smooth(pitch,p,dt,ms*.001f);
    }
};
struct Axis {
    bool seeded=false;
    float lastTarget=0,lastActual=0,targetRate=0,actualRate=0,error=0,predicted=0,integral=0,output=0;
    void idle(){seeded=false;targetRate=actualRate=integral=output=error=predicted=0;}
    float step(float target,float current,float dt,float response,float leadMs,float lo,float hi){
        if(!std::isfinite(target)||!std::isfinite(current)){idle();return 0.f;}
        dt=clampDt(dt);response=std::clamp(response,.5f,1.8f);leadMs=std::clamp(leadMs,0.f,80.f);
        if(!seeded){lastTarget=target;lastActual=current;seeded=true;}
        targetRate=smooth(targetRate,std::clamp((target-lastTarget)/dt,-240.f,240.f),dt,.045f);
        actualRate=smooth(actualRate,std::clamp((current-lastActual)/dt,-240.f,240.f),dt,.060f);
        lastTarget=target;lastActual=current;
        predicted=std::clamp(target+std::clamp(targetRate*leadMs*.001f,-8.f,8.f),lo,hi);
        error=target-current;
        const float kp=.055f*response;
        const float predictionWeight=leadMs/35.f;
        const float ff=std::clamp(.0025f*predictionWeight*targetRate*response,-.28f,.28f);
        const float damping=std::clamp(.0015f*actualRate,-.18f,.18f);
        // Small, slow integral for stock camera recentering/deadband: sign changes
        // release stored effort, and saturation never winds it up.
        if(error*integral<0.f)integral=smooth(integral,0.f,dt,.060f);
        if(std::abs(error)<.35f)integral=smooth(integral,0.f,dt,.35f);
        const float provisional=kp*(predicted-current)+ff-damping+integral;
        if(std::abs(provisional)<.94f&&std::abs(error)>.35f)
            integral=std::clamp(integral+.018f*response*error*dt,-.18f,.18f);
        float drive=kp*(predicted-current)+ff-damping+integral;
        if(std::abs(error)<.30f&&std::abs(targetRate)<3.f&&std::abs(actualRate)<3.f&&std::abs(integral)<.035f)drive=0.f;
        // Quiet near the center but get through the game's small-input dead zone.
        if(std::abs(error)>1.25f&&std::abs(actualRate)<4.f&&std::abs(drive)>.04f&&std::abs(drive)<.105f)
            drive=std::copysign(.105f,drive);
        output=polarity*std::clamp(drive,-.98f,.98f);
        return output;
    }
};
}
