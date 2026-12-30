#pragma once
#include <array>
#include <algorithm>
#include <cmath>
namespace udihandling {
enum Field {BrakeForce,BrakeBias,SteeringLock,Grip,TractionBias,LowSpeedLoss,Fields};
struct Config {
    int brake=90, bias=5, lock=85, grip=100, traction=0, lowSpeed=100, ebd=0;
};
inline bool valid(int i,float v){
    if(!std::isfinite(v))return false;
    switch(i){
      case BrakeBias:case TractionBias:return v>=0.f&&v<=1.f;
      case SteeringLock:return v>.01f&&v<1.571f;
      default:return v>0.f&&v<10.f;
    }
}
inline bool approximately(float a,float b){return std::abs(a-b)<=.0005f+std::abs(b)*.0005f;}
inline float target(int i,float base,const Config& c,float extra=0.f){
    switch(i){
      case BrakeForce:return c.brake==100?base:std::clamp(base*c.brake*.01f,.001f,9.99f);
      // Do not reduce an already front-biased stock car unless explicitly requested.
      case BrakeBias:return std::clamp(base+float(c.bias)*.01f+extra,0.f,1.f);
      case SteeringLock:return c.lock==100?base:std::clamp(base*c.lock*.01f,.011f,1.56f);
      case Grip:return c.grip==100?base:std::clamp(base*c.grip*.01f,.001f,9.99f);
      case TractionBias:return std::clamp(base+float(c.traction)*.01f,0.f,1.f);
      case LowSpeedLoss:return c.lowSpeed==100?base:std::clamp(base*c.lowSpeed*.01f,.001f,9.99f);
      default:return base;
    }
}
// Optional EBD proxy: use the measured front-load share only for verified
// 4 wheel vehicles. It never commands brakes or alters steering input.
inline float extraBias(float baseline,float frontShare,float brake,float speed,int strength,bool validLoads){
    if(!validLoads||!std::isfinite(frontShare)||brake<=.2f||speed<8.33f)return 0.f;
    const float pedal=std::clamp((brake-.2f)/.6f,0.f,1.f);
    const float speedBlend=std::clamp((speed-8.33f)/8.33f,0.f,1.f);
    return std::clamp(frontShare-baseline-.02f,0.f,.05f)*pedal*speedBlend*std::clamp(strength*.01f,0.f,1.f);
}
inline float smoothExtra(float previous,float goal,float dt){
    dt=std::clamp(dt,0.f,.25f);
    return previous+std::clamp((goal-previous)*std::min(dt*5.f,1.f),-.12f*dt,.12f*dt);
}
struct Slot{float stock=0,last=0,actual=0;bool supported=false,owned=false,blocked=false,readOK=false;};
struct Session {
    std::array<Slot,Fields> slots{};
    bool captured=false;
    int writes=0,failures=0,conflicts=0;
    template<class Get>void capture(Get get){
        *this={};captured=true;
        for(int i=0;i<Fields;++i){auto& p=slots[i];float v=0;
            p.supported=get(i,v)&&valid(i,v);p.readOK=p.supported;
            if(p.supported)p.stock=p.last=p.actual=v;
        }
    }
    template<class Get,class Set>void apply(const Config& cfg,float extra,Get get,Set set){
        for(int i=0;i<Fields;++i){auto& p=slots[i];if(!p.supported||p.blocked)continue;
            float v=0;p.readOK=get(i,v)&&valid(i,v);
            if(!p.readOK){++failures;continue;}
            p.actual=v;
            // Another owner changed this field. Do not fight the other mod.
            if(!approximately(v,p.last)){p.blocked=true;p.owned=false;++conflicts;continue;}
            float want=target(i,p.stock,cfg,i==BrakeBias?extra:0.f);
            if(approximately(want,v))continue;
            const bool accepted=set(i,want);
            if(!accepted){++failures;p.blocked=true;continue;}
            ++writes;p.last=want;p.owned=!approximately(want,p.stock);
            float check=0;p.readOK=get(i,check)&&valid(i,check);
            if(!p.readOK){++failures;continue;}
            p.actual=check;
            if(!approximately(check,want)){++failures;p.blocked=true;
                p.last=check;p.owned=!approximately(check,p.stock);
            }else {p.last=check;p.owned=!approximately(check,p.stock);}
        }
    }
    template<class Get,class Set>bool restore(Get get,Set set){
        bool complete=true;
        for(int i=0;i<Fields;++i){auto& p=slots[i];if(!p.owned)continue;
            float v=0;if(!get(i,v)||!valid(i,v)){++failures;complete=false;continue;}
            if(approximately(v,p.stock)){p.actual=p.last=v;p.owned=false;continue;}
            if(!approximately(v,p.last)){p.owned=false;++conflicts;continue;}
            if(!set(i,p.stock)){++failures;complete=false;continue;}
            float check=0;if(!get(i,check)||!approximately(check,p.stock)){++failures;complete=false;continue;}
            p.actual=p.last=check;p.owned=false;++writes;
        }return complete;
    }
    unsigned mask()const{unsigned m=0;for(int i=0;i<Fields;++i)if(slots[i].supported)m|=1u<<i;return m;}
    unsigned ownedMask()const{unsigned m=0;for(int i=0;i<Fields;++i)if(slots[i].owned)m|=1u<<i;return m;}
};
}

