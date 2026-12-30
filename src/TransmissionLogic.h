#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace uditrans {
enum Mode {Simple=0,Real=1,HPattern=2};
enum Selection{Neutral=0,Forward=1,Reverse=-1,Sport=2,Manual=3,Parking=4};
struct Input{float speed=0,rpm=0,redline=0,gas=0,brake=0,clutch=0;int slot=0,current=1,top=0;bool reverse=false;float ratios[17]{};uint64_t now=0;float idle=800;bool hand=false;bool shiftUp=false,shiftDown=false;};
struct Config{int mode=Simple,dSlot=2,rSlot=-1,sSlot=3;float clutchThreshold=.6f,bite=.55f;bool stall=true;int nSlot=0;float sportBias=.55f,coast=.65f;int pSlot=1;int mSlot=4;float clutchWidth=.70f,clutchCouplingCurve=1.f;};
struct Command{int selection=Neutral,gear=0,low=0,high=0;float gas=0,brake=0,engagement=0;bool rejected=false,ownClutch=false,stallRequest=false;float rev=-1;bool coastApplied=false;};
inline const char* modeName(int m){return m==Simple?"Simple Automatic":m==Real?"Real Automatic":m==HPattern?"H-pattern":"Invalid";}
inline const char* selectName(int s){return s==Neutral?"N":s==Forward?"D":s==Reverse?"R":s==Sport?"S":s==Parking?"P":"M";}
inline bool slotsOK(const Config& c){return c.dSlot>=1&&c.dSlot<=7&&(c.rSlot==-1||(c.rSlot>=1&&c.rSlot<=7))&&c.sSlot>=0&&c.sSlot<=7&&c.dSlot!=c.rSlot&&(c.sSlot==0||(c.sSlot!=c.dSlot&&c.sSlot!=c.rSlot))&&c.nSlot>=0&&c.nSlot<=7&&(c.nSlot==0||(c.nSlot!=c.dSlot&&c.nSlot!=c.rSlot&&c.nSlot!=c.sSlot))&&c.pSlot>=0&&c.pSlot<=7&&(c.pSlot==0||(c.pSlot!=c.dSlot&&c.pSlot!=c.rSlot&&c.pSlot!=c.sSlot&&c.pSlot!=c.nSlot))&&c.mSlot>=0&&c.mSlot<=7&&(c.mSlot==0||(c.mSlot!=c.dSlot&&c.mSlot!=c.rSlot&&c.mSlot!=c.sSlot&&c.mSlot!=c.nSlot&&c.mSlot!=c.pSlot));}
inline int freeManualSlot(Config c){c.mSlot=0;const int order[]={4,5,6,7,1,2,3};for(int k:order){c.mSlot=k;if(slotsOK(c))return k;}return 0;} 
inline float clutchEngagement(float p,float bite,float width=.70f,float curve=1.f){
    if(!std::isfinite(p))return 0.f;
    bite=std::clamp(bite,.25f,.85f);width=std::clamp(width,.20f,.90f);
    curve=std::clamp(curve,.50f,2.f);
    const float full=std::max(.01f,bite-width*.5f),open=std::min(.99f,bite+width*.5f);
    // Keep the bite point at the centre of the engagement window, including
    // when the user's range is asymmetrically clipped at a pedal endpoint.
    const float x=p<=bite?.5f+.5f*std::clamp((bite-p)/(bite-full),0.f,1.f):
        .5f*std::clamp((open-p)/(open-bite),0.f,1.f);
    return std::pow(x*x*(3.f-2.f*x),curve);
}
inline bool clutchShiftReady(float p,const Config& c){
    return std::isfinite(p)&&p>=c.clutchThreshold&&clutchEngagement(p,c.bite,c.clutchWidth,c.clutchCouplingCurve)<=.04f;
}
inline float sportUp(float pedal,float bias){return std::clamp(.30f+std::clamp(bias,0.f,1.f)*.18f+.50f*std::pow(std::clamp(pedal,0.f,1.f),.85f),.30f,.96f);}
inline float sportDown(float pedal,float bias){return std::clamp(.18f+.13f*std::clamp(bias,0.f,1.f)+.18f*std::clamp(pedal,0.f,1.f),.18f,.49f);}
inline float coastSignal(float speed,float strength){ if(speed<=.30f||speed>=6.f)return 0;float ramp=std::min(std::clamp((speed-.30f)/.65f,0.f,1.f),std::clamp((6.f-speed)/2.5f,0.f,1.f));return .09f*std::clamp(strength,0.f,1.f)*ramp;}
struct Logic{
    int priorMode=-1,selection=Neutral,manual=0,sportGear=1;uint64_t hold=0,lastShift=0,stallAt=0,previousTick=0;
    bool stalled=false,blockedDirection=false,shiftBlocked=false,parkBlocked=false;float freeRpm=0;bool sportWas=false; bool handoff=false; int handoffSlot=0;int paddleGear=1;uint64_t paddleShiftAt=0;
    void reset(){*this=Logic{};}
    static bool stopped(const Input& i){return i.speed<.35f;}
    static bool canSwap(const Input& i){return std::isfinite(i.speed)&&i.speed>=0;}
    static bool safeDownshift(const Input& i,int target){
        if(target<=0||i.current<=0||target>=i.current||i.speed<2.f)return true;
        if(i.current>16||target>16||i.ratios[i.current]<=0||i.ratios[target]<=0||i.redline<1000||i.rpm<0)return false;
        return i.rpm*i.ratios[target]/i.ratios[i.current]<=i.redline*.97f;
    }
    void restart(){stalled=false;stallAt=0;}
    void adaptiveSport(const Input& i,const Config& c,Command& o,float g,float b){
        if(!sportWas){sportGear=std::clamp(i.current,1,i.top);lastShift=i.now;sportWas=true;}
        if(i.speed<1.1f&&sportGear!=1){sportGear=1;lastShift=i.now;}
        if(i.redline>=1000&&i.now-lastShift>=450){
            int nextGear=sportGear;
            if(i.rpm>i.redline*sportUp(g,c.sportBias)&&g>.035f&&b<.04f&&sportGear<i.top)nextGear++;
            else if(i.rpm<i.redline*sportDown(g,c.sportBias)&&sportGear>1&&safeDownshift(i,sportGear-1))nextGear--;
            if(nextGear!=sportGear){sportGear=nextGear;lastShift=i.now;}
        }
        o.selection=Sport;o.low=o.high=o.gear=sportGear;o.gas=b>.08f?0:g;o.engagement=1;
    }
    void gentleCoast(const Input& i,const Config& c,Command& o){
        if(i.hand||o.rejected||i.brake>.01f||i.gas>.025f||o.selection==Neutral||o.selection==Parking||o.engagement<.8f||stalled)return;
        if(c.mode==HPattern&&(o.gear!=1&&o.gear!=-1))return;
        float cmd=coastSignal(i.speed,c.coast);
        if(cmd>0&&std::abs(o.gas)<.025f){o.gas=(o.selection==Reverse||o.gear==-1)?-cmd:cmd;o.coastApplied=true;}
    }
    Command step(const Input& i,const Config& c){
        Command o{};o.brake=i.brake;
        if(i.top<1||i.top>16||!std::isfinite(i.speed)||i.speed<0||!std::isfinite(i.rpm)||c.mode<0||c.mode>2)return o;
        if(c.mode!=priorMode){
            reset();priorMode=c.mode;selection=c.mode==Simple?(i.current==-1&&!stopped(i)&&i.reverse?Reverse:Forward):Neutral;lastShift=i.now;
            // Keep the currently engaged forward/reverse gear during a moving handoff.
            // A mismatched physical lever is not a new shift until clutch or lever action.
            if(c.mode==HPattern&&(!stopped(i)||i.slot==i.current)&&((i.current>=1&&i.current<=i.top)||(i.current==-1&&i.reverse))){
                manual=i.current;handoff=i.slot!=manual&&i.slot!=0;
                handoffSlot=i.slot;
                if(i.slot==0)manual=0;
            }
        }
        float dt=previousTick&&i.now>=previousTick?std::min(.15f,float(i.now-previousTick)/1000.f):.016f;previousTick=i.now;
        float g=std::clamp(i.gas,0.f,1.f),b=std::clamp(i.brake,0.f,1.f);
        if(c.mode==Simple){
            if(selection==Reverse&&!i.reverse)selection=Forward;
            bool request=stopped(i)&&(selection==Reverse ? (g>.12f&&b<.025f):(b>.12f&&g<.025f&&i.reverse));
            if(!request)hold=0;
            else{if(!hold)hold=i.now;if(i.now-hold>=220){selection=selection==Reverse?Forward:Reverse;hold=0;}}
            o.selection=selection;
            if(selection==Reverse){o.gear=o.low=o.high=-1;o.gas=g>.05f?0:-b;o.brake=g;o.ownClutch=true;o.engagement=1;}
            else if(selection==Forward){o.low=1;o.high=i.top;o.gas=b>.08f?0:g;o.engagement=1;}
            if(o.selection!=Sport)sportWas=false;
        }else if(c.mode==Real){
            if(!slotsOK(c)){o.rejected=true;selection=Neutral;o.ownClutch=true;return o;}
            int next=i.slot==0||(c.nSlot&&i.slot==c.nSlot)?Neutral:(i.slot==c.dSlot?Forward:(i.slot==c.rSlot&&i.reverse?Reverse:(c.sSlot&&i.slot==c.sSlot?Sport:(c.mSlot&&i.slot==c.mSlot?Manual:Neutral))));
            // P is a standstill-only parking brake hold with open driveline.
            // No new brake command at speed; a rejected P must be reselected.
            const bool wantsPark=c.pSlot&&i.slot==c.pSlot;
            if(!wantsPark)parkBlocked=false;
            if(selection==Parking&&!wantsPark&&b<.10f)next=Parking;
            else if(wantsPark){
                if(selection==Parking)next=Parking;
                else if(parkBlocked||!stopped(i)||g>.05f){parkBlocked=true;next=Neutral;o.rejected=true;}
                else next=Parking;
            }
            if(next==Parking){
                selection=Parking;blockedDirection=false;sportWas=false;
                o.selection=Parking;o.ownClutch=true;o.engagement=0;o.gas=0;o.brake=1.f;
                return o;
            }
            if(next==Neutral)blockedDirection=false;
            if(next!=selection&&next!=Neutral){
                bool opposite=(next==Reverse&&i.current!= -1)||(next!=Reverse&&i.current==-1);
                if((opposite&&!stopped(i))||(opposite&&g>.05f))blockedDirection=true;
            }
            if(blockedDirection){next=Neutral;o.rejected=true;}
            if(next==Manual&&!stopped(i)&&(i.current<1||i.current>i.top)){next=Neutral;o.rejected=true;}
            if(next==Manual&&selection!=Manual){paddleGear=stopped(i)?1:std::clamp(i.current,1,i.top);paddleShiftAt=0;}
            if(next==Sport&&selection!=Sport){sportGear=std::clamp(i.current,1,i.top);lastShift=i.now;}
            selection=next;o.selection=selection;
            if(next==Reverse){o.gear=o.low=o.high=-1;o.gas=b>.08f?0:-g;o.ownClutch=true;o.engagement=1;}
            if(next==Forward){o.low=1;o.high=i.top;o.gas=b>.08f?0:g;o.engagement=1;}
            if(next==Manual){
                paddleGear=std::clamp(paddleGear,1,i.top);
                if(stopped(i)){paddleGear=1;paddleShiftAt=0;}
                else if(i.shiftUp!=i.shiftDown&&(!paddleShiftAt||(i.now>=paddleShiftAt&&i.now-paddleShiftAt>=120))&&i.current==paddleGear){
                    int target=paddleGear+(i.shiftUp?1:-1);
                    if(target>=1&&target<=i.top){
                        if(i.shiftUp||safeDownshift(i,target)){paddleGear=target;paddleShiftAt=i.now;}
                        else o.rejected=true;
                    }
                }
                o.low=o.high=o.gear=paddleGear;o.gas=b>.08f?0:g;o.engagement=1;
            }
            if(next==Sport)adaptiveSport(i,c,o,g,b);else sportWas=false;
        }else{
            o.ownClutch=true;
            bool disengaged=clutchShiftReady(i.clutch,c);
            int request=i.slot;
            if(handoff){if(disengaged||i.slot!=handoffSlot)handoff=false;else request=manual;}
            if(disengaged&&request==-1&&i.current==-1&&manual==-1)shiftBlocked=false;
            if(request==0){manual=0;shiftBlocked=false;}
            else if(request==99){manual=0;o.rejected=true;}
            else if(request!=manual){
                if(shiftBlocked||!disengaged||request>i.top||(request==-1&&(!i.reverse||!stopped(i)))||request< -1||
                    (request>0&&i.current==-1&&!stopped(i))||!safeDownshift(i,request)){manual=0;shiftBlocked=true;o.rejected=true;}
                else{manual=request;lastShift=i.now;}
            }
            selection=manual?Manual:Neutral;o.selection=selection;
            if(manual){
                o.low=o.high=o.gear=manual;
                o.engagement=clutchEngagement(i.clutch,c.bite,c.clutchWidth,c.clutchCouplingCurve);
                o.gas=b>.08f?0:(manual<0?-g:g);
                if(c.stall&&!stalled&&i.speed<.8f&&o.engagement>.65f&&g<.10f&&i.rpm<std::max(i.idle*1.12f,550.f)){
                    if(!stallAt)stallAt=i.now;
                    if(i.now-stallAt>=350){stalled=true;o.stallRequest=true;}
                }else stallAt=0;
            }else stallAt=0;
            if(stalled){o.gas=0;o.engagement=0;return o;}
            if(!manual||o.engagement<.05f){
                if((g>.025f||i.speed<.3f)&&i.rpm>250&&i.redline>1000&&i.idle>200&&i.idle<i.redline){
                    float target=i.idle+(i.redline-i.idle)*g;
                    if(freeRpm<=0)freeRpm=std::clamp(i.rpm,i.idle,i.redline);
                    freeRpm+=std::clamp(target-freeRpm,-4500.f*dt,7500.f*dt);
                    o.rev=std::clamp(freeRpm,i.idle,i.redline);
                }
                o.gas=0;
            }else freeRpm=0;
            gentleCoast(i,c,o);return o;
        }
        if(o.selection==Neutral){
            o.ownClutch=true;
            if((g>.025f||i.speed<.3f)&&i.rpm>250&&i.redline>1000&&i.idle>200&&i.idle<i.redline){
                if(freeRpm<=0)freeRpm=std::clamp(i.rpm,i.idle,i.redline);
                float target=i.idle+(i.redline-i.idle)*g;
                freeRpm+=std::clamp(target-freeRpm,-4500.f*dt,7500.f*dt);
                o.rev=std::clamp(freeRpm,i.idle,i.redline);
            }
        }else freeRpm=0;
        gentleCoast(i,c,o);return o;
    }
};
}



