#pragma once
#include <algorithm>
#include <cmath>

namespace udiroad {
inline float sat(float x){return std::clamp(x,0.f,1.f);}
inline float smooth(float lo,float hi,float x){const float t=sat((x-lo)/(hi-lo));return t*t*(3.f-2.f*t);}
inline float lpf(float old,float v,float dt,float tau){return old+(v-old)*(1.f-std::exp(-dt/tau));}
struct Input {
    float speed=0,mass=0,left=0,right=0,vertical=0,legacy=0;
    bool verticalOK=false;
};
struct Config {bool enabled=true;float road=1.f,bump=1.5f,texture=1.f;};
struct Result {float commonRate=0,diffRate=0,verticalAccel=0,rough=0,kick=0,texture=0,output=0;};
struct Model {
    bool initialized=false,prevZOK=false;
    float prevCommon=0,prevDiff=0,prevZ=0,slowCommon=0,slowDiff=0,slowZ=0,envelope=0,phase=0;
    void reset(){*this={};}
    Result step(const Input& i,const Config& c,float dt){
        Result r; r.output=std::isfinite(i.legacy)?std::clamp(i.legacy,-1.f,1.f):0.f;
        if(!c.enabled||c.road<=0){reset();return r;}
        if(!std::isfinite(i.speed)||!std::isfinite(i.mass)||!std::isfinite(i.left)||!std::isfinite(i.right)||
           !std::isfinite(dt)||dt<.003f||dt>.12f||i.speed<.8f||i.mass<200.f||i.mass>30000.f||
           i.left<0||i.right<0||i.left>150000.f||i.right>150000.f){
            reset();return r;
        }
        const float nominal=i.mass*9.81f*.52f;
        const float common=(i.left+i.right)/nominal,diff=(i.left-i.right)/nominal;
        const bool zOK=i.verticalOK&&std::isfinite(i.vertical)&&std::abs(i.vertical)<35.f;
        if(!initialized){initialized=true;prevCommon=common;prevDiff=diff;prevZ=i.vertical;prevZOK=zOK;return r;}
        float dc=std::clamp((common-prevCommon)/dt,-12.f,12.f);
        float dd=std::clamp((diff-prevDiff)/dt,-12.f,12.f);
        float dz=(zOK&&prevZOK)?std::clamp((i.vertical-prevZ)/dt,-25.f,25.f):0.f;
        prevCommon=common;prevDiff=diff;prevZ=i.vertical;prevZOK=zOK;
        // Suppress gradual pitch/roll, constant road grade and load transfer.
        slowCommon=lpf(slowCommon,dc,dt,.22f);slowDiff=lpf(slowDiff,dd,dt,.22f);
        slowZ=lpf(slowZ,dz,dt,.25f);
        r.commonRate=dc-slowCommon;r.diffRate=dd-slowDiff;
        r.verticalAccel=zOK?dz-slowZ:0.f;
        const float contact=smooth(.15f,.60f,common);
        const float speed=smooth(.8f,3.0f,i.speed);
        const float loadEvidence=std::max(std::abs(r.commonRate)*.95f,std::abs(r.diffRate));
        const float bodyEvidence=std::abs(r.verticalAccel)*.20f;
        // Body motion augments, but cannot create an effect without a
        // small corroborating wheel-load change (or road gradient noise).
        const float rough=smooth(.18f,1.8f,std::max(loadEvidence,bodyEvidence*smooth(.08f,.30f,loadEvidence)))*contact;
        envelope=lpf(envelope,rough,dt,rough>envelope?.035f:.15f);
        if(contact<=.001f){envelope=0;return r;}
        r.rough=envelope;
        // Asymmetric front-load impulses supply signed rack kick; common
        // load/vertical impulses excite a short speed-related texture envelope.
        // On an ideally smooth road the envelope decays to silence.
        phase=std::remainder(phase+6.28318530718f*std::clamp(7.f+.13f*i.speed,7.f,13.f)*dt,6.28318530718f);
        const float gain=std::clamp(c.bump,0.f,3.f)*sat(c.road)*speed*contact;
        r.kick=(.20f*std::tanh(r.diffRate*.85f)+.065f*std::tanh(r.commonRate*.75f))*gain;
        r.texture=.24f*envelope*std::sin(phase)*std::clamp(c.texture,0.f,2.f)*gain;
        r.output=std::clamp(r.output+r.kick+r.texture,-.55f,.55f);
        return r;
    }
};
}

namespace udiindicator {
// Queue no more than one native property request per game/script frame.
// Disabling an existing lamp is sent before enabling another lamp.
enum Mode {Off,Left,Right,Hazard};
struct Command {bool valid=false,left=false,on=false;};
struct State {
    Mode mode=Off;
    bool sentLeft=false,sentRight=false,known=false,requested=false;
    void reset(){*this={};}
    void select(bool left,bool right,bool hazard){
        if(!left&&!right&&!hazard)return;requested=true;
        if(hazard)mode=mode==Hazard?Off:Hazard;
        else if(left)mode=mode==Left?Off:Left;
        else if(right)mode=mode==Right?Off:Right;
    }
    Command next(){
        if(!requested)return {};
        const bool l=mode==Left||mode==Hazard,r=mode==Right||mode==Hazard;
        // First user action: establish both sides explicitly. For hazards
        // they are activated separately on successive game frames.
        if(!known){known=true;sentLeft=!l;sentRight=!r;}
        if(sentLeft&&!l){sentLeft=false;return {true,true,false};}
        if(sentRight&&!r){sentRight=false;return {true,false,false};}
        if(!sentLeft&&l){sentLeft=true;return {true,true,true};}
        if(!sentRight&&r){sentRight=true;return {true,false,true};}
        return {};
    }
};
}

