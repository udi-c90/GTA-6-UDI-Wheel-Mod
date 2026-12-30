#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace udimouse {
struct Look {
    float yaw=0,pitch=0;
    uint64_t lastMove=0;
    bool moved=false,returning=false;
    void reset(){*this={};}
    void step(bool enable,bool autoReturn,uint64_t now,float dt,float dx,float dy,float gain,int delaySeconds,bool invertY=false){
        if(!enable){reset();return;}
        if(!std::isfinite(dx)||!std::isfinite(dy)){dx=dy=0;}
        if(std::abs(dx)>.01f||std::abs(dy)>.01f){
            const float scale=.12f*std::clamp(gain,0.f,3.f);
            yaw=std::clamp(yaw-std::clamp(dx,-800.f,800.f)*scale,-175.f,175.f);
            pitch=std::clamp(pitch-std::clamp(dy,-800.f,800.f)*scale*(invertY?-1.f:1.f),-80.f,80.f);
            lastMove=now;moved=true;returning=false;
        }else if(autoReturn&&moved&&now>=lastMove&&now-lastMove>=uint64_t(std::clamp(delaySeconds,1,15))*1000){
            returning=true;
            const float decay=std::exp(-std::clamp(dt,0.f,.1f)/.22f);
            yaw*=decay;pitch*=decay;
            if(std::abs(yaw)<.02f&&std::abs(pitch)<.02f){yaw=pitch=0;moved=returning=false;}
        }else returning=false;
    }
    uint64_t idle(uint64_t now) const {return moved&&now>=lastMove?now-lastMove:0;}
};
}
