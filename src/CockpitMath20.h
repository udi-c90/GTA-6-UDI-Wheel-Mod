#pragma once
#include <cmath>
#include <algorithm>
namespace cabmath {
constexpr float pi=3.14159265358979323846f;
constexpr float rad=pi/180.f;
inline float vertical(float horizontal,float aspect=16.f/9.f){
    return 2.f*std::atan(std::tan(std::clamp(horizontal,50.f,120.f)*rad*.5f)/aspect)/rad;
}
inline bool validFov(float f){return std::isfinite(f)&&((f>=.25f&&f<=3.1f)||(f>=15.f&&f<=140.f));}
inline float fov(float stock,bool overrideFov,int horizontal){
    return overrideFov?vertical(float(horizontal))*(stock<=3.1f?rad:1.f):stock;
}
inline float wrap(float x,float period){return std::remainder(x,period);}
inline float rotationUnit(float yaw,float pitch,float roll,float forwardX,float forwardY){
    // Compare the vehicle yaw with its forward direction; GTA native rotations usually use radians.
    if(std::max({std::abs(yaw),std::abs(pitch),std::abs(roll)})>2*pi+.1f)return 1.f;
    float heading=std::atan2(-forwardX,forwardY);
    float eRad=std::abs(wrap(yaw-heading,2*pi));
    float eDeg=std::abs(wrap(yaw*rad-heading,2*pi));
    return eDeg+.10f<eRad?1.f:rad;
}
inline float lookTarget(int d){return d==2?180.f:d<0?85.f:d>0?-85.f:0.f;}
inline float smoothLook(float current,float target,float dt){
    return current+(target-current)*(1.f-std::exp(-std::clamp(dt,0.f,.1f)/.075f));
}
}
