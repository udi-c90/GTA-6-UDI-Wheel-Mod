#pragma once
#include "StockLookMath25.h"
#include "MouseLook23.h"
#include "CabCamera23.h"
#include "FirstPersonPolicy29.h"
namespace stockhead25 {
struct Native {
    bool api=false,sittingApi=false,enterApi=false,jumpApi=false,seatVerified=false;
    int state=0,lastFrame=-1,guardReason=0;
    Entity owner{},seatProbe{},viewOwner{};
    udi29::FirstPersonPolicy view{};
    int fpFlag=0,fpSeated=-1,fpRendering=0;float fpGameDistance=-1,fpFinalDistance=-1;
    void clearView(){viewOwner={};view.clear();fpFlag=fpRendering=0;fpSeated=-1;fpGameDistance=fpFinalDistance=-1;}
    Axis yaw{},pitch{};
    PoseFilter filtered{};
    udimouse::Look mouse{};
    float targetYaw=0,targetPitch=0,actualYaw=0,actualPitch=0,rawYaw=0,rawPitch=0,commandYaw=0,commandPitch=0;
    float requestedYaw=0,requestedPitch=0,stepMs=0,previousYaw=0,previousPitch=0;
    bool sentYaw=false,sentPitch=false,haveMeasurement=false;
    uint64_t lastTick=0,manualAt=0,writes=0,holdUntil=0,guardCount=0,packetAge=0;
    void init(){
        api=true;
        for(uint64_t h:{0xB7CB1BED799F158Eull,0xF467A691A6ACDFDFull,0xA7D6A859FDAD2D4Aull,0x311391AF095691A5ull,0xE391F2AC5DB3E2CBull,0xBF1794B1E83F8039ull,0xFB7667553B540AC9ull,0x57FC07D866552144ull,0x045C4FA1175DA798ull})
            if(!nativeExists(h))api=false;
        sittingApi=nativeExists(0x86DCF03D57F755E2ull);
        enterApi=nativeExists(0xA8DDB87144F9D4D4ull);
        jumpApi=nativeExists(0xDFBB49C9BCC22001ull);
        modLog(api?"UDI alpha29: native look fixed radians / responsive control":"UDI alpha29: native first-person look unavailable");
    }
    const char* status()const{
        switch(state){case 1:return "Native: select first person (F7)";case 2:return "Native first person: responsive yaw / pitch";case 3:return "Native: waiting for tracker";case 4:return "Native look API unavailable";case 5:return "Native: camera transition / input released";default:return "Native look inactive";}
    }
    void reset(int next=0){
        owner={};yaw={};pitch={};filtered.reset();mouse.reset();
        targetYaw=targetPitch=actualYaw=actualPitch=rawYaw=rawPitch=commandYaw=commandPitch=requestedYaw=requestedPitch=stepMs=previousYaw=previousPitch=0;
        sentYaw=sentPitch=haveMeasurement=false;lastTick=manualAt=holdUntil=0;lastFrame=-1;guardReason=0;state=next;
    }
    void release(int reason){
        yaw.idle();pitch.idle();commandYaw=commandPitch=0;sentYaw=sentPitch=false;guardReason=reason;
    }
    bool eligible(cabcam::Camera& cam,Entity ped,Entity car,float speed){
        if(!api||!ped.valid()||!car.valid()){clearView();return false;}
        if(viewOwner!=car){clearView();viewOwner=car;}
        fpSeated=sittingApi?int(PED::IS_PED_SITTING_IN_VEHICLE(ped,car)!=0):-1;
        fpRendering=CAM::IS_GAMEPLAY_CAM_RENDERING()!=0;
        bool transition=(enterApi&&PED::IS_PED_GETTING_INTO_A_VEHICLE(ped))||(jumpApi&&PED::IS_PED_JUMPING_OUT_OF_VEHICLE(ped));
        if(!fpRendering||transition)return view.accept(fpRendering,transition,false,false,-1,speed);
        fpFlag=CAM::IS_FIRST_PERSON_CAMERA_ACTIVE(TRUE,TRUE,TRUE)!=0;
        auto head=PED::GET_PED_BONE_COORDS(ped,cabcam::Camera::headId,Vector3{});
        auto eye=CAM::GET_GAMEPLAY_CAM_COORD(),rot=CAM::GET_GAMEPLAY_CAM_ROT(2);
        float fov=CAM::GET_GAMEPLAY_CAM_FOV();
        bool headOK=cabcam::Camera::finite(head);
        bool gameOK=cabcam::Camera::finite(eye)&&cabcam::Camera::finite(rot)&&cabmath::validFov(fov);
        fpGameDistance=gameOK&&headOK?std::sqrt(cabcam::Camera::dist2(eye,head)):-1;
        fpFinalDistance=-1;bool finalOK=false;
        if(cam.finalApi){
            auto e=CAM::GET_FINAL_RENDERED_CAM_COORD(),r=CAM::GET_FINAL_RENDERED_CAM_ROT(2);
            float f=CAM::GET_FINAL_RENDERED_CAM_FOV();
            finalOK=cabcam::Camera::finite(e)&&cabcam::Camera::finite(r)&&cabmath::validFov(f);
            if(finalOK&&headOK)fpFinalDistance=std::sqrt(cabcam::Camera::dist2(e,head));
        }
        float d=finalOK?fpFinalDistance:fpGameDistance;
        return view.accept(fpRendering,transition,fpFlag,finalOK||gameOK,d<0?INFINITY:d,speed);
    }
    void step(bool enable,bool first,Entity car,uint64_t now,int frame,int trackingState,const udihead::Pose& hp,uint64_t age,int mappedLook,bool mouseEnable,bool rawMouse,float dx,float dy,float gain,int delay,bool invertY,float nativeSmooth,float response,float prediction,Hash lr,Hash ud){
        if(!enable){if(state||owner.valid())reset();return;}
        if(!api){reset(4);return;}
        if(!first||!car.valid()){reset(1);return;}
        if(owner!=car){
            reset();owner=car;lastTick=now;holdUntil=now+90;
            modLog("UDI alpha29: stock first-person headtracking context");
        }
        if(frame>=0&&frame==lastFrame)return;
        lastFrame=frame;
        const float dt=float(now-lastTick)*.001f;lastTick=now;stepMs=dt*1000.f;packetAge=age;
        if(trackingState!=2&&trackingState!=3){state=3;release(6);mouse.reset();filtered.reset();return;}
        state=trackingState==2?2:3;
        requestedYaw=hp.yaw;requestedPitch=hp.pitch;
        filtered.step(requestedYaw,requestedPitch,dt,trackingState==2?nativeSmooth:120.f);
        rawYaw=CAM::GET_GAMEPLAY_CAM_RELATIVE_HEADING();rawPitch=CAM::GET_GAMEPLAY_CAM_RELATIVE_PITCH();
        sentYaw=sentPitch=false;commandYaw=commandPitch=0;guardReason=0;
        if(!valid(rawYaw,rawPitch)){
            if(now>=holdUntil)++guardCount;
            holdUntil=now+250;haveMeasurement=false;state=5;release(3);return;
        }
        actualYaw=degrees(rawYaw);actualPitch=degrees(rawPitch);
        mouse.step(mouseEnable,true,now,dt,rawMouse?dx:0.f,rawMouse?dy:0.f,gain,delay,invertY);
        targetYaw=std::clamp(filtered.yaw+mouse.yaw,-135.f,135.f);
        // Alpha24 stock camera pitch actually reached -23 to +26 degrees.
        // Match that observed envelope rather than saturating at unreachable 55 deg.
        targetPitch=std::clamp(filtered.pitch+mouse.pitch,-25.f,28.f);
        bool discontinuity=haveMeasurement&&dt<.2f&&jump(previousYaw,previousPitch,actualYaw,actualPitch,dt);
        previousYaw=actualYaw;previousPitch=actualPitch;haveMeasurement=true;
        // Exit / look-behind transitions caused a 160-degree jump with a stationary
        // head in Alpha24. Never learn units or change polarity in that situation.
        if(discontinuity||(std::abs(actualYaw)>145.f&&std::abs(targetYaw)<125.f)){
            if(now>=holdUntil)++guardCount;
            holdUntil=now+250;state=5;release(4);return;
        }
        if(now<holdUntil){state=5;release(1);return;}
        if(dt>.16f){holdUntil=now+80;state=5;++guardCount;release(5);return;}
        if(rawMouse&&(std::abs(dx)>.01f||std::abs(dy)>.01f))manualAt=now;
        if(mappedLook||(manualAt&&now-manualAt<45)){release(2);return;}
        commandYaw=yaw.step(targetYaw,actualYaw,dt,response,prediction,-135.f,135.f);
        commandPitch=pitch.step(targetPitch,actualPitch,dt,response,prediction,-25.f,28.f);
        if(commandYaw!=0)sentYaw=PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,lr,commandYaw)!=0;
        if(commandPitch!=0)sentPitch=PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,ud,commandPitch)!=0;
        if(sentYaw||sentPitch)++writes;
    }
};
}
