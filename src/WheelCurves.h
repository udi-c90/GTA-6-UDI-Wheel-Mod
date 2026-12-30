#pragma once
#include <algorithm>
#include <cmath>
namespace curves {
inline float steer(int raw,int left,int center,int right,float dead,float anti,float gamma,float gain,bool invert) {
    if(!(left<center&&center<right))return 0;
    float x=raw<center?float(raw-center)/float(center-left):float(raw-center)/float(right-center);
    x=std::clamp(x,-1.f,1.f);
    float m=std::abs(x),d=std::clamp(dead,0.f,.5f),a=std::clamp(anti,0.f,.5f);
    if(m<=d)return 0;
    m=std::pow((m-d)/(1-d),std::clamp(gamma,.25f,3.f));
    m=std::clamp((a+(1-a)*m)*gain,0.f,1.f);
    return std::copysign(m,x)*(invert?-1.f:1.f);
}
// Progressive centre response; retains full steering lock and low-speed response.
inline float speedSteer(float x,float speed,float centerGain,float startKmh,float fullKmh) {
    if(!std::isfinite(speed)||!std::isfinite(x))return 0;
    float t=std::clamp((speed*3.6f-startKmh)/std::max(5.f,fullKmh-startKmh),0.f,1.f);
    t=t*t*(3.f-2.f*t);
    float gain=1.f-t*(1.f-std::clamp(centerGain,.25f,1.f));
    float a=std::clamp(std::abs(x),0.f,1.f);
    return std::copysign(a*(gain+(1.f-gain)*a*a),x);
}
inline float pedal(int raw,int rest,int full,float dead,float gamma) {
    if(rest==full)return 0;
    float x=std::clamp(float(raw-rest)/float(full-rest),0.f,1.f);
    float d=std::clamp(dead,0.f,.5f);
    return x<=d?0:std::pow((x-d)/(1-d),std::clamp(gamma,.25f,3.f));
}
}
