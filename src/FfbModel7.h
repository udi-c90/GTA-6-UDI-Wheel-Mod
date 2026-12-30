#pragma once
#include "FfbProtocol7.h"
namespace ffb {
struct Input {
    float speed=0,physical=0,steer=0,lock=0,gas=0,brake=0,rpm=0,mass=0,grip=1;
    float loadL=0,loadR=0,rollingL=0,rollingR=0,heading=0;
    float forward=0,side=0,motionToPhysical=1;
    bool headingOK=false,contact=false,motionOK=false;
};
struct Gains{float master=.5f,sat=.8f,dampLow=.3f,dampHigh=.12f,road=.25f,slip=.2f,impact=.15f,engine=0,brake=.1f,minimum=.03f,park=.25f,dampMid=.4f,satLow=.85f,satMid=1.f,satHigh=1.1f,progression=1.65f,underGain=.75f,overGain=.65f,peakDeg=8.f,driftRelief=.83f;
    bool simulation=false;
    float tyre=.85f,caster=.30f,assist=.35f,wheelbase=2.70f,dynamicDamp=.40f,staticDamp=.20f,minDamp=0,
        speedSens=.60f,friction=.05f,inertia=0,smoothMs=18.f,responseGamma=1.f,fxGain=.45f,
        slew=5.f,curbs=.08f,absGain=.10f,simMin=.04f,softLock=.35f,physicalRange=900.f,effectiveRange=900.f;
    float centerStability=0.f,centerWindowDeg=40.f,centerDamp=.45f;
};
struct Model {
    bool initialized=false; float prevL=0,prevR=0,prevSpeed=0,prevHeading=0,roadFiltered=0,impact=0,yaw=0,slip=0;
    bool prevHeadingOK=false;
    float frontSlip=0,rearSlip=0,understeer=0,oversteer=0,response=0,counterTarget=0,counterWeight=0,beta=0;
    float prevSide=0,lateralAccel=0,projectedSlip=0,brakingSlip=0,trail=1,tyreMoment=0,casterMoment=0,curbEnvelope=0,axleDemand=0;
    float centerGuard=0,preGuardSat=0,centerSpring=0;
    static float smooth01(float a){a=u(a);return a*a*(3.f-2.f*a);}
    void reset(){*this=Model{};}
    bool update(const Input& i,const Gains& g,float dt,Packet& p,bool singleTrack=false){
        if(!std::isfinite(i.speed)||i.speed<0||i.speed>150||!signedUnit(i.physical)||!signedUnit(i.steer)||
           !std::isfinite(i.lock)||i.lock<=0||i.lock>1.571f||!std::isfinite(i.mass)||i.mass<(singleTrack?80.f:200.f)||i.mass>30000||
           !std::isfinite(i.loadL)||!std::isfinite(i.loadR)||i.loadL<0||i.loadR<0||i.loadL>100000||i.loadR>100000||
           !std::isfinite(i.rollingL)||!std::isfinite(i.rollingR)||std::abs(i.rollingL)>250||std::abs(i.rollingR)>250||
           !std::isfinite(dt)||dt<=0||dt>.2f){reset();return false;}
        float nominal=i.mass*9.81f*.52f;
        float load=std::clamp((i.loadL+i.loadR)/nominal,0.f,1.5f),contactScale=u(load*2.f);
        float speedFade=u(i.speed/2.5f),parkFade=1.f-u(i.speed/3.f);
        float speedKmh=i.speed*3.6f;
        auto profile=[&](float lo,float mid,float hi){float t=speedKmh<=30?u(speedKmh/30.f):u((speedKmh-30.f)/80.f);t=t*t*(3-2*t);return speedKmh<=30?lo+(mid-lo)*t:mid+(hi-mid)*t;};
        float slipNow=i.speed>2.f?u(std::max(std::abs(std::abs(i.rollingL)-i.speed),std::abs(std::abs(i.rollingR)-i.speed))/std::max(i.speed,3.f)):0;
        slip+=(slipNow-slip)*u(dt*16.f);
        // Heading is derived from the forward vector and is always in radians.
        const bool motion=i.motionOK&&i.headingOK&&std::isfinite(i.heading)&&std::isfinite(i.forward)&&std::isfinite(i.side);
        float yawNow=0;
        if(initialized&&prevHeadingOK&&motion)
            yawNow=std::clamp(std::remainder(i.heading-prevHeading,6.28318530718f)/dt,-3.f,3.f);
        yaw+=(yawNow-yaw)*u(dt*12.f);
        // Estimated bicycle model: lateral slip at front/rear axles, using 2.7 m wheelbase.
        // Fade in at road speed; reverse and missing telemetry use the progressive angle curve.
        const float peak=std::clamp(g.peakDeg,4.f,18.f)*.01745329252f;
        // A sliding car may still be moving fast while forward speed is falling.
        // Fade by total road speed, with a forward-motion gate that excludes reverse.
        const float lateralWeight=motion?(g.simulation?u((i.speed-1.f)/2.5f)*u((i.forward-.35f)/1.5f):u((i.speed-2.5f)/5.5f)*u((i.forward-.8f)/2.2f)):0.f;
        const float axle=g.simulation?std::clamp(g.wheelbase*.5f,singleTrack?.5f:.9f,singleTrack?1.3f:2.f):(singleTrack?.75f:1.35f);
        const float wheelAngle=i.steer*i.lock;
        float aFront=0,aRear=0,pathAngle=0,betaNow=0;
        if(lateralWeight>0){
            pathAngle=std::atan2(i.side+yaw*axle,std::max(i.forward,g.simulation?1.f:1.5f));
            betaNow=std::atan2(i.side,std::max(i.forward,g.simulation?1.f:1.5f));
            aFront=std::clamp(wheelAngle-pathAngle,-1.3f,1.3f);
            aRear=std::clamp(-std::atan2(i.side-yaw*axle,std::max(i.forward,g.simulation?1.f:1.5f)),-1.3f,1.3f);
        }
        beta+=(betaNow-beta)*u(dt*16.f);
        frontSlip+=(aFront-frontSlip)*u(dt*(g.simulation?23.f:16.f));
        rearSlip+=(aRear-rearSlip)*u(dt*(g.simulation?23.f:16.f));
        const float frontExcess=u((std::abs(frontSlip)-peak)/(peak*1.7f))*lateralWeight;
        const float rearExcess=u((std::abs(rearSlip)-peak*.60f)/(peak*1.15f));
        const float rearDominance=u((std::abs(rearSlip)-.55f*std::abs(frontSlip))/(peak*.8f));
        const float sideEvidence=u((std::abs(beta)-peak*.50f)/(peak*.70f));
        const float bodySlide=u((std::abs(beta)-peak*.36f)/(peak*.95f))*u((std::abs(i.side)-.35f)/.8f);
        const float rearEvidence=u((std::abs(rearSlip)-peak*.40f)/(peak*1.0f));
        const float overNow=g.simulation?u(std::max(rearEvidence*rearDominance,bodySlide*.85f))*lateralWeight:
            rearExcess*std::max(rearDominance,sideEvidence)*lateralWeight;
        const float underNow=frontExcess*(1.f-.75f*overNow);
        understeer+=(underNow-understeer)*u(dt*10.f);
        oversteer+=(overNow-oversteer)*u(dt*(overNow>oversteer?18.f:9.f));
        // Full steering travel now increases effort continuously instead of clipping at 18%.
        const float x=u(.65f*std::abs(i.physical)+.35f*std::abs(i.steer));
        const float exponent=std::clamp(g.progression,.8f,2.4f);
        const float angleResponse=.15f*x+.85f*std::pow(x,exponent);
        const float tireDemand=u(std::abs(frontSlip)/peak);
        response=u(angleResponse*(1.f+.40f*lateralWeight*tireDemand));
        const float grip=std::isfinite(i.grip)?std::clamp(i.grip,0.f,2.f):1.f;
        float restoring=-std::copysign(response,i.physical)*(1.f-u(g.underGain)*understeer*lateralWeight);
        // Countersteer has a separate torque channel, independent of Self-aligning
        // torque and the normal speed-centering profile. Aim to align front tyres
        // with their actual path, within this vehicle's physical steering lock.
        // At alignment the force is zero, rather than pushing through the stop.
        counterTarget=std::clamp(pathAngle,-i.lock,i.lock);
        const float orientation=i.motionToPhysical<0?-1.f:1.f;
        const float error=counterTarget-wheelAngle;
        const float absError=std::max(0.f,std::abs(error)-.012f);
        const float counterResponse=std::copysign(u(absError/std::max(.07f,peak*.9f)),error)*orientation;
        counterWeight=u(oversteer*lateralWeight*u(g.overGain)*1.35f)*contactScale*u(grip);
        // Reduce stock centering as the rear breaks free; do not make high damping
        // or a low SAT slider cancel the intended corrective force.
        restoring*=1.f-.85f*counterWeight;
        float center=restoring*speedFade*std::min(load,1.f)*
            u(grip)*std::clamp(1.f-slip*.85f,.15f,1.f)*profile(g.satLow,g.satMid,g.satHigh);
        p.counter=clamp(counterResponse*.68f*counterWeight*std::min(load,1.f)*std::clamp(1.f-slip*.25f,.75f,1.f));
        p.counterRelief=u(counterWeight*u(g.driftRelief));
        // Simulation model telemetry: projected tread slip, lateral acceleration
        // from the derivative of local lateral velocity plus yaw * forward speed.
        float latNow=(initialized&&motion&&prevHeadingOK)?std::clamp((i.side-prevSide)/dt+yaw*i.forward,-16.f,16.f):0.f;
        lateralAccel+=(latNow-lateralAccel)*u(dt*12.f);
        prevSide=(motion?i.side:0.f);
        float longNow=slipNow,brakeNow=0;
        if(motion&&i.speed>2.f){
            const float vf=i.forward*std::cos(wheelAngle)+(i.side+yaw*axle)*std::sin(wheelAngle);
            const float halfTrack=singleTrack?0.f:.75f;
            const float vL=std::abs(vf+yaw*halfTrack*std::cos(wheelAngle)),vR=std::abs(vf-yaw*halfTrack*std::cos(wheelAngle));
            const float rL=std::abs(i.rollingL),rR=std::abs(i.rollingR);
            longNow=u(.5f*(std::abs(rL-vL)/std::max(vL,3.f)+std::abs(rR-vR)/std::max(vR,3.f)));
            brakeNow=u(.5f*(std::max(0.f,vL-rL)/std::max(vL,3.f)+std::max(0.f,vR-rR)/std::max(vR,3.f)));
        }
        projectedSlip+=(longNow-projectedSlip)*u(dt*16.f);brakingSlip+=(brakeNow-brakingSlip)*u(dt*16.f);
        if(initialized){
            float dL=(i.loadL-prevL)/nominal,dR=(i.loadR-prevR)/nominal;
            // Differential and common load changes produce estimated road detail.
            float transient=clamp(((dL-dR)*8.f+(dL+dR)*3.f)*.035f/std::max(dt,.008f));
            roadFiltered+=(transient-roadFiltered)*u(dt*24.f);
            const float asym=std::abs(dL-dR),common=std::abs(dL+dR);
            float edge=u((asym-.065f)*5.f)*u((asym-common*.25f)*6.f);
            curbEnvelope=std::max(curbEnvelope*std::exp(-dt*12.f),edge);
            float decel=std::abs(i.speed-prevSpeed)/dt;
            impact=std::max(0.f,impact-dt*2.8f);
            if(i.contact&&decel>6.f)impact=std::max(impact,u((decel-6.f)/24.f));
        }
        initialized=true;prevL=i.loadL;prevR=i.loadR;prevSpeed=i.speed;prevHeading=i.heading;prevHeadingOK=motion;
        p.sat=clamp(center*g.sat);
        p.damp=u((profile(g.dampLow,g.dampMid,g.dampHigh))*contactScale*(1.f-.35f*slip));
        p.park=u(g.park*parkFade*contactScale);
        p.road=clamp(roadFiltered*speedFade*contactScale*g.road);
        float slipEffect=std::sqrt(std::max(std::max(slip,.45f*std::max(understeer,oversteer))-.012f,0.f));
        p.slip=u(slipEffect*1.6f*speedFade*contactScale*g.slip);
        p.impact=u(impact*g.impact);
        p.rpm=std::isfinite(i.rpm)?std::clamp(i.rpm,0.f,15000.f):0.f;
        p.engine=u((p.rpm>400?u(p.rpm/6000.f)*(.25f+.75f*u(i.gas)):0.f)*g.engine);
        p.brake=u(u(i.brake)*slipEffect*speedFade*contactScale*g.brake*1.5f);
        p.master=u(g.master);p.minForce=std::clamp(g.minimum,0.f,calCap);
        centerGuard=0;preGuardSat=p.sat;centerSpring=0;
        if(g.simulation){
            // Physically inspired aligning moment, not a reconstruction of GTA tyre
            // rack force: pneumatic trail falls beyond the estimated peak slip.
            const float q=std::abs(frontSlip)/peak;
            const float drop=u((q-.75f)/1.45f);
            trail=1.f-u(g.underGain)*drop*drop*(3.f-2.f*drop);
            const float tyreForce=std::tanh(frontSlip/peak*1.7f);
            axleDemand=clamp(lateralAccel/9.81f);
            // Use inertial corner demand only when it agrees with the tyre slip
            // sign or when the slip measurement is close to zero.
            float accelForce=0;
            if(tyreForce*axleDemand>=0.f)accelForce=axleDemand;
            else if(std::abs(frontSlip)<.02f)accelForce=axleDemand*.35f;
            float combined=clamp(.72f*tyreForce+.28f*accelForce);
            const float combinedGrip=std::clamp(1.f-.50f*projectedSlip,.5f,1.f);
            const float speedFactor=1.f-u(g.speedSens)*.35f*(1.f-u(i.speed/25.f));
            const float assisted=1.f-u(g.assist)*.55f*(1.f-u(i.speed/22.f));
            const float alignWeight=lateralWeight;
            const float normalForce=std::min(load,1.20f)*u(grip)*speedFade*speedFactor*assisted;
            tyreMoment=-combined*trail*u(g.tyre)*alignWeight*orientation*combinedGrip;
            // Small geometric caster component; stronger angle fallback if motion is not valid.
            casterMoment=-std::copysign(angleResponse,i.physical)*u(g.caster)*(.35f+.65f*(1.f-alignWeight));
            const float fallback=-std::copysign(angleResponse,i.physical)*.55f*(1.f-alignWeight);
            // Rear slip provides additional steering-path guidance but front tyre
            // moment already responds continuously even before the slide threshold.
            const float rearAssist=u(oversteer*u(g.overGain)*1.25f)*contactScale*alignWeight;
            counterWeight=rearAssist;
            p.sat=clamp((tyreMoment+casterMoment+fallback)*(1.f-.45f*rearAssist)*normalForce*u(g.sat));
            p.counter=clamp(counterResponse*.72f*rearAssist*std::min(load,1.f)*u(grip)*std::clamp(1.f-projectedSlip*.25f,.75f,1.f));
            p.counterRelief=u(rearAssist*u(g.driftRelief));
            // Static mechanical resistance plus genuinely speed-related damping.
            p.damp=u(std::max(u(g.minDamp)*.60f,u(g.staticDamp)*.38f+u(g.dynamicDamp)*(.12f+.55f*u(i.speed/28.f)))*contactScale);
            p.park=u(g.park*parkFade*contactScale);
            // Surface detail is deliberately subordinate to the aligning moment.
            p.road=std::clamp(roadFiltered*speedFade*contactScale*u(g.road)*.46f,-.21f,.21f);
            p.curbs=u(curbEnvelope*u(g.curbs)*speedFade*contactScale);
            float scrub=u(std::max(std::abs(frontSlip),std::abs(rearSlip))/peak-.30f);
            p.slip=u(std::sqrt(u(std::max(projectedSlip,scrub*.55f)))*u(g.slip)*.60f*speedFade*contactScale);
            p.brake=u(u(i.brake)*std::sqrt(brakingSlip)*u(g.brake)*.60f*speedFade*contactScale);
            // Inferred brake-slip pulse, not a readout of the game's ABS controller.
            p.absVib=u(u((i.brake-.12f)/.45f)*u((brakingSlip-.07f)/.23f)*(1.f-.75f*u((brakingSlip-.70f)/.25f))*u(g.absGain)*speedFade*contactScale);
            p.impact=u(impact*u(g.impact));p.engine=u(p.engine*.75f);
            p.simulation=1;p.friction=u(g.friction)*contactScale;p.inertia=u(g.inertia)*contactScale;
            p.smoothingMs=std::clamp(g.smoothMs,0.f,100.f);p.responseGamma=std::clamp(g.responseGamma,.5f,2.f);
            p.fxGain=u(g.fxGain);p.slewRate=std::clamp(g.slew,1.f,8.f);p.minForce=std::clamp(g.simMin,0.f,calCap);
            const float ratio=std::clamp(g.effectiveRange/std::max(g.physicalRange,180.f),.1f,1.f);
            p.softStop=ratio<.999f?-std::copysign(u((std::abs(i.physical)-ratio)/.07f)*u(g.softLock),i.physical):0.f;
            // Small corrections at speed: a delayed slip-derived moment can
            // keep pulling across centre after the physical wheel reverses.
            // Retain full tyre/countersteer cues outside the centre window and
            // during genuine slides. Use a smooth, bounded physical spring
            // and speed-dependent damping only in ordinary near-centre driving.
            const float window=std::clamp(g.centerWindowDeg/std::max(g.physicalRange*.5f,90.f),.01f,.45f);
            const float nearCenter=1.f-smooth01((std::abs(i.physical)-window*.55f)/(window*.45f));
            const float speedGuard=smooth01((speedKmh-35.f)/30.f);
            const float slideGuard=1.f-smooth01((std::max(oversteer,understeer)-.08f)/.22f);
            centerGuard=u(g.centerStability)*nearCenter*speedGuard*slideGuard*alignWeight*contactScale;
            preGuardSat=p.sat;
            centerSpring=-std::clamp(i.physical*2.15f,-.27f,.27f)*normalForce*u(g.sat);
            const float keep=(1.f-centerGuard)*(1.f-centerGuard);
            p.sat=clamp(keep*p.sat+(1.f-keep)*centerSpring);
            p.damp=u(p.damp+u(g.centerDamp)*centerGuard);
            p.fxGain*=1.f-.65f*centerGuard;
            p.minForce*=1.f-.70f*centerGuard;
            p.smoothingMs*=1.f-.45f*centerGuard;
        }
        return true;
    }
};
}
