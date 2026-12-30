#pragma once
#include <cmath>
#include <algorithm>
namespace cam22 {
struct P {float x=0,y=0,z=0;};
inline P add(P a,P b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline P sub(P a,P b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline P mul(P a,float k){return {a.x*k,a.y*k,a.z*k};}
inline float dot(P a,P b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float norm(P a){return std::sqrt(dot(a,a));}
inline bool finite(P a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
inline P unit(P a){float n=norm(a);return n>.001f?mul(a,1.f/n):P{};}
inline bool localValid(P a){return finite(a)&&norm(a)<8.f;}
inline bool basisValid(P a,P b,P c){
    if(!finite(a)||!finite(b)||!finite(c))return false;
    for(float n:{norm(a),norm(b),norm(c)})if(n<.07f||n>.13f)return false;
    a=unit(a);b=unit(b);c=unit(c);
    return std::abs(dot(a,b))<.15f&&std::abs(dot(a,c))<.15f&&std::abs(dot(b,c))<.15f;
}
inline P toBone(P worldDelta,P bx,P by,P bz){return {dot(worldDelta,unit(bx)),dot(worldDelta,unit(by)),dot(worldDelta,unit(bz))};}
inline P seat(P base,float height,float forward,P tracking){return add(base,{tracking.x,forward+tracking.z,height+tracking.y});}
inline float error(P actual,P expected,P previous){return std::min(norm(sub(actual,expected)),norm(sub(actual,previous)));}
struct ViewLatch {
    bool blocked=false;
    void newContext(){blocked=false;}
    void f7(bool active){blocked=active||!blocked;}
    bool want(bool automatic,bool first)const{return !blocked&&(automatic||first);}
};
}
