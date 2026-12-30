#pragma once
#include "FfbModel7.h"
namespace udi30 {
// Estimated helm/handlebar resistance using live input and motion only;
// never claim a wheel load or tyre force where the SDK supplies none.
struct Surface {
    bool initialized=false,verticalKnown=false;float previousZ=0,previousSpeed=0,detail=0,impact=0;
    void reset(){*this=Surface{};}
    bool update(bool boat,const ffb::Input& i,const ffb::Gains& g,float z,bool zOK,float dt,ffb::Packet& p){
        using namespace ffb;
        if(!std::isfinite(i.speed)||i.speed<0||i.speed>150||!signedUnit(i.physical)||!signedUnit(i.steer)||!std::isfinite(dt)||dt<=0||dt>.2f){reset();return false;}
        zOK=zOK&&std::isfinite(z)&&std::abs(z)<35;
        const float kph=i.speed*3.6f;
        auto profile=[&](float lo,float mid,float hi){float t=kph<=30?u(kph/30):u((kph-30)/80);t=t*t*(3-2*t);return kph<=30?lo+(mid-lo)*t:mid+(hi-mid)*t;};
        const float speedFade=u(i.speed/(boat?12.f:8.f));
        const float x=u(.35f*std::abs(i.physical)+.65f*std::abs(i.steer));
        const float progressive=.15f*x+.85f*std::pow(x,std::clamp(g.progression,.8f,2.4f));
        const float thrust=u(i.gas), grip=boat?(.20f+.60f*speedFade+.20f*thrust):(.30f+.70f*speedFade);
        const float slide=i.motionOK&&std::isfinite(i.side)&&std::isfinite(i.forward)&&i.speed>2.f?u(std::abs(i.side)/std::max(i.speed,2.f)):0;
        const float resistance=(boat?.48f:.58f)*grip*(1.f-.35f*u(g.underGain)*slide);
        p.sat=clamp(-std::copysign(progressive,i.physical)*resistance*u(g.sat)*profile(g.satLow,g.satMid,g.satHigh));
        p.counter=0;p.counterRelief=0;
        p.damp=u((g.simulation?std::max(u(g.minDamp)*.60f,u(g.staticDamp)*.38f+u(g.dynamicDamp)*(.12f+.55f*speedFade)):profile(g.dampLow,g.dampMid,g.dampHigh))*(boat?.85f:1.f));
        p.park=u(g.park*(1.f-u(i.speed/3.f))*(boat?.20f:.60f));
        float wave=0;if(initialized&&verticalKnown&&zOK)wave=clamp((z-previousZ)/std::max(dt,.008f)/(boat?12.f:18.f));
        detail+=(wave-detail)*u(dt*16.f);
        if(initialized){float decel=std::abs(i.speed-previousSpeed)/dt;impact=std::max(0.f,impact-dt*2.8f);if(i.contact&&decel>6)impact=std::max(impact,u((decel-6)/24));}
        previousSpeed=i.speed;previousZ=zOK?z:0;verticalKnown=zOK;initialized=true;
        p.road=std::clamp(detail*speedFade*u(g.road)*(boat?.25f:.35f),-.22f,.22f);
        p.slip=u(slide*speedFade*u(g.slip)*(boat?.25f:.40f));
        p.impact=u(impact*u(g.impact));p.rpm=std::isfinite(i.rpm)?std::clamp(i.rpm,0.f,15000.f):0.f;
        p.engine=u((p.rpm>400?u(p.rpm/6000.f)*(.25f+.75f*thrust):0.f)*g.engine);
        // No fictitious ABS/tyre scrub on water or unknown wheel telemetry.
        p.brake=p.absVib=p.curbs=0;p.master=u(g.master);p.minForce=std::clamp(g.minimum,0.f,calCap);
        if(g.simulation){p.simulation=1;p.friction=u(g.friction);p.inertia=u(g.inertia);p.smoothingMs=std::clamp(g.smoothMs,0.f,100.f);p.responseGamma=std::clamp(g.responseGamma,.5f,2.f);p.fxGain=u(g.fxGain);p.slewRate=std::clamp(g.slew,1.f,8.f);p.minForce=std::clamp(g.simMin,0.f,calCap);
            const float ratio=std::clamp(g.effectiveRange/std::max(g.physicalRange,180.f),.1f,1.f);
            p.softStop=ratio<.999f?-std::copysign(u((std::abs(i.physical)-ratio)/.07f)*u(g.softLock),i.physical):0.f;
        }
        return true;
    }
};
}
