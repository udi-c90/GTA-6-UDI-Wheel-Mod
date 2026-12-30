#define NOMINMAX
#include "FfbModel7.h"
#include <fstream>
#include <cstdio>
#include <cmath>
#include <vector>
#include <algorithm>
int main(){
    std::ifstream in("build_temp/alpha13_replay.tsv");
    if(!in)return 2;
    ffb::Gains g{.70f,.60f,.05f,.62f,.30f,.40f,.15f,.20f,.25f,.12f,.15f,.30f,.15f,.40f,1.10f,1.65f,.65f,.85f,8.f,.68f};g.simulation=true;
    ffb::Model m;ffb::Input i;ffb::Packet p;
    unsigned long long tick=0,last=0;
    int valid=0,motion=0,n=0,corner=0,straight=0,overN=0,clip=0,reverseCounter=0;
    double oldSatSum=0,newSatSum=0,oldDampSum=0,newDampSum=0,oldCorner=0,newCorner=0,oldStraight=0,newStraight=0,oldOver=0,newOver=0,oldMotorCorner=0,newMotorCorner=0,oldCounter=0,newCounter=0,roadMax=0;
    float heading=0,yaw,prevSat,prevCounter,prevDamp,prevOver,oldRear,prevPhysical=0,velocity=0;
    while(in>>tick>>valid>>motion>>i.speed>>i.physical>>i.steer>>i.lock>>i.mass>>i.grip>>i.loadL>>i.loadR>>i.rollingL>>i.rollingR>>i.forward>>i.side>>yaw>>prevSat>>prevCounter>>prevDamp>>prevOver>>oldRear>>i.gas>>i.brake>>i.rpm){
        if(!valid){m.reset();last=0;heading=0;velocity=0;prevPhysical=i.physical;continue;}
        float dt=last&&tick>last?float(tick-last)/1000.f:.016f;
        if(dt>.2f){m.reset();dt=.016f;heading=0;velocity=0;}
        last=tick; heading=std::remainder(heading+yaw*dt,6.28318530718f);
        i.motionOK=i.headingOK=motion!=0;i.heading=heading;
        p=ffb::Packet{};p.active=1;p.seq=1;p.motorLimit=.85f;
        if(!m.update(i,g,dt,p))continue;
        ++n;p.sat=ffb::clamp(p.sat*1.5f);p.counter=std::clamp(p.counter*1.5f,-.85f,.85f);
        velocity+=(std::clamp((i.physical-prevPhysical)/dt,-8.f,8.f)-velocity)*std::min(dt*18.f,1.f);prevPhysical=i.physical;
        const double prev=std::abs(prevSat+prevCounter),next=std::abs(p.sat+p.counter);
        oldSatSum+=std::abs(prevSat);newSatSum+=std::abs(p.sat);
        oldDampSum+=prevDamp;newDampSum+=p.damp;
        if(i.forward>5&&std::abs(i.steer)>.05f&&std::abs(i.steer)<.70f&&prevOver<.05f){
            ++corner;oldCorner+=prev;newCorner+=next;
            oldMotorCorner+=std::abs(ffb::softMinimum(float(prev),.595f,.12f,.64f));
            newMotorCorner+=std::abs(ffb::softMinimum(float(next),.595f,.04f,1.f));
        }
        if(i.forward>5&&std::abs(i.steer)<.015f&&std::abs(i.side)<.3f&&std::abs(yaw)<.06f){
            ++straight;oldStraight+=prev;newStraight+=next;
        }
        if(prevOver>.05f&&i.forward>3){
            ++overN;oldOver+=prev;newOver+=next;oldCounter+=std::abs(prevCounter);newCounter+=std::abs(p.counter);
        }
        if(i.forward<0&&std::abs(p.counter)>.001f)++reverseCounter;
        roadMax=std::max(roadMax,double(std::abs(p.road)));
        auto mix=ffb::mixDetailed(p,velocity,0,float(tick%100000)/1000.f);
        if(mix.clipping)++clip;
        if(std::abs(mix.output)>.59501f)return 3;
    }
    printf("Replay valid %d: normal SAT abs old %.4f new %.4f; damping old %.4f new %.4f\n",n,oldSatSum/n,newSatSum/n,oldDampSum/n,newDampSum/n);
    printf("Ordinary moving corners %d: aligning signal old %.4f new %.4f; predicted zero-wheel-velocity motor old %.4f new %.4f\n",corner,oldCorner/corner,newCorner/corner,oldMotorCorner/corner,newMotorCorner/corner);
    printf("Straight low-motion %d: aligning signal old %.4f new %.4f\n",straight,oldStraight/straight,newStraight/straight);
    printf("Old oversteer >.05 %d: combined alignment old %.4f new %.4f; independent counter old %.4f new %.4f\n",overN,oldOver/overN,newOver/overN,oldCounter/overN,newCounter/overN);
    printf("Approximate mix clipping samples %d, reverse counter violations %d, new max road signal %.4f\n",clip,reverseCounter,roadMax);
    return n>100&&corner>0&&overN>0&&reverseCounter==0&&newCorner>oldCorner&&newDampSum<oldDampSum?0:4;
}
