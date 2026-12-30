#pragma once
#include <algorithm>
#include <cmath>
namespace stockhead24 {
constexpr float deg=57.29577951308232f;
inline float wrap(float x){return std::remainder(x,360.f);}
struct AngleScale {
    float scale=1.f;
    bool known=false,flipped=false;
    // The two native getter conventions differ by 57.3. Use the independent
    // vehicle/camera world rotation as evidence, not a hardcoded unit guess.
    float read(float raw,float world){
        if(!std::isfinite(raw)||!std::isfinite(world))return 0.f;
        if(std::abs(raw)>6.4f){scale=1.f;known=true;}
        else if(std::abs(raw)>.10f&&std::abs(world)>3.f){
            const float a=std::abs(std::abs(raw)-std::abs(world));
            const float b=std::abs(std::abs(raw*deg)-std::abs(world));
            if(std::abs(a-b)>3.f&&std::min(a,b)<12.f){scale=a<b?1.f:deg;known=true;}
        }
        if(std::abs(raw*scale)>4.f&&std::abs(world)>4.f&&std::abs(std::abs(raw*scale)-std::abs(world))<12.f)
            flipped=(raw<0)!=(world<0);
        return std::clamp(raw*scale*(flipped?-1.f:1.f),-180.f,180.f);
    }
};
struct Axis {
    float last=0,previousTarget=0,previousCommand=0,polarity=-1.f;
    int contrary=0;
    bool seen=false,adjusted=false;
    void idle(){seen=false;previousCommand=0;contrary=0;}
    float step(float target,float current){
        if(!std::isfinite(target)||!std::isfinite(current)){idle();return 0;}
        // Only correct a demonstrably reversed axis once per camera context.
        // Never learn while the user is moving the mouse or the target is turning fast.
        if(seen&&!adjusted&&std::abs(previousCommand)>.18f&&std::abs(target-previousTarget)<2.5f){
            const float delta=wrap(current-last);
            if(std::abs(delta)>.25f&&std::abs(delta)<18.f){
                if(delta*previousCommand*polarity<0.f)++contrary;else contrary=0;
                if(contrary>=4){polarity=-polarity;adjusted=true;contrary=0;}
            }
        }
        last=current;previousTarget=target;seen=true;
        const float error=target-current;
        previousCommand=std::abs(error)<.65f?0.f:polarity*std::clamp(error*.032f,-.85f,.85f);
        return previousCommand;
    }
};
}
