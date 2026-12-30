#pragma once
#include "StockLookMath24.h"
#include "MouseLook23.h"
#include "CabCamera23.h"
namespace stockhead24 {
struct Native {
    bool api=false;
    int state=0,lastFrame=-1; // 0 off/script owns, 1 stock first-person not active, 2 live, 3 waiting/stale, 4 unsupported
    Entity owner{};
    Axis yaw{},pitch{};
    AngleScale yawScale{},pitchScale{};
    udimouse::Look mouse{};
    float targetYaw=0,targetPitch=0,actualYaw=0,actualPitch=0,rawYaw=0,rawPitch=0,commandYaw=0,commandPitch=0;
    bool sentYaw=false,sentPitch=false;
    uint64_t lastTick=0,manualAt=0,writes=0;
    void init(){
        api=true;
        for(uint64_t h:{0xB7CB1BED799F158Eull,0xF467A691A6ACDFDFull,0xA7D6A859FDAD2D4Aull,0x311391AF095691A5ull,0xE391F2AC5DB3E2CBull,0xBF1794B1E83F8039ull,0x3CD34B701F635079ull,0xFB7667553B540AC9ull,0x57FC07D866552144ull,0x045C4FA1175DA798ull})
            if(!nativeExists(h))api=false;
        modLog(api?"UDI alpha24: native first-person look input available":"UDI alpha24: native first-person look unavailable");
    }
    const char* status()const{
        switch(state){case 1:return "Native: select first person (F7)";case 2:return "Native first person: yaw / pitch";case 3:return "Native: waiting for tracker";case 4:return "Native look API unavailable";default:return "Native look inactive";}
    }
    void reset(int next=0){
        owner={};yaw={};pitch={};yawScale={};pitchScale={};mouse.reset();
        targetYaw=targetPitch=actualYaw=actualPitch=rawYaw=rawPitch=commandYaw=commandPitch=0;
        sentYaw=sentPitch=false;lastTick=manualAt=0;lastFrame=-1;state=next;
    }
    bool eligible(cabcam::Camera& cam,Entity ped){
        if(!api||!ped.valid())return false;
        Vector3 eye{},rot{};float fov=0;
        return cam.firstPerson(PED::GET_PED_BONE_COORDS(ped,cabcam::Camera::headId,Vector3{}),eye,rot,fov);
    }
    void step(bool enable,bool first,Entity car,uint64_t now,int frame,int trackingState,const udihead::Pose& hp,int mappedLook,bool mouseEnable,bool rawMouse,float dx,float dy,float gain,int delay,bool invertY,Hash lr,Hash ud){
        if(!enable){if(state||owner.valid())reset();return;}
        if(!api){reset(4);return;}
        if(!first||!car.valid()){reset(1);return;}
        if(owner!=car){reset();owner=car;lastTick=now;modLog("UDI alpha24: stock first-person headtracking context");}
        if(frame>=0&&frame==lastFrame)return;
        lastFrame=frame;
        const float dt=float(now-lastTick)*.001f;lastTick=now;
        if(trackingState!=2&&trackingState!=3){state=3;yaw.idle();pitch.idle();mouse.reset();commandYaw=commandPitch=0;sentYaw=sentPitch=false;return;}
        state=trackingState==2?2:3;
        const auto vr=ENTITY::GET_ENTITY_ROTATION(car,2),cr=CAM::GET_GAMEPLAY_CAM_ROT(2);
        if(!cabcam::Camera::finite(vr)||!cabcam::Camera::finite(cr)){yaw.idle();pitch.idle();return;}
        float unit=cabmath::rad;
        if(nativeExists(0xA44F6468DBED263Full)){
            const auto v=ENTITY::GET_ENTITY_FORWARD_VECTOR(car);
            if(cabcam::Camera::finite(v))unit=cabmath::rotationUnit(vr.z,vr.x,vr.y,v.x,v.y);
        }
        const float worldYaw=wrap((cr.z-vr.z)/unit),worldPitch=wrap((cr.x-vr.x)/unit);
        rawYaw=CAM::GET_GAMEPLAY_CAM_RELATIVE_HEADING();rawPitch=CAM::GET_GAMEPLAY_CAM_RELATIVE_PITCH();
        sentYaw=sentPitch=false;commandYaw=commandPitch=0;
        if(!std::isfinite(rawYaw)||!std::isfinite(rawPitch)){yaw.idle();pitch.idle();return;}
        actualYaw=yawScale.read(rawYaw,worldYaw);actualPitch=pitchScale.read(rawPitch,worldPitch);
        // Input-only backend: never create/attach/move a camera, nor hide the driver.
        // Mouse remains stock while moving; a separate raw-delta offset is returned
        // towards the live tracker pose once the configured inactivity delay expires.
        mouse.step(mouseEnable,true,now,dt,rawMouse?dx:0.f,rawMouse?dy:0.f,gain,delay,invertY);
        targetYaw=std::clamp(hp.yaw+mouse.yaw,-135.f,135.f);
        targetPitch=std::clamp(hp.pitch+mouse.pitch,-55.f,55.f);
        if(rawMouse&&(std::abs(dx)>.01f||std::abs(dy)>.01f))manualAt=now;
        if(mappedLook||(manualAt&&now-manualAt<85)){yaw.idle();pitch.idle();return;}
        commandYaw=yaw.step(targetYaw,actualYaw);commandPitch=pitch.step(targetPitch,actualPitch);
        if(commandYaw!=0)sentYaw=PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,lr,commandYaw)!=0;
        if(commandPitch!=0)sentPitch=PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,ud,commandPitch)!=0;
        if(sentYaw||sentPitch)++writes;
    }
};
}
