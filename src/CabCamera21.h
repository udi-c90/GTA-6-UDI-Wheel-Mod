#pragma once
#include "CockpitMath20.h"
#include "HeadTracking21.h"
#include "CabVisibility21.h"
namespace cabcam {
struct Camera {
    int handle=0; Entity owner{}; Vector3 anchor{},angle{};
    float fov=0,rotationUnit=cabmath::rad,lookYaw=0,requestedFov=0,renderedFov=0,poseError=0;
    uint64_t started=0,lastTick=0,reacquireAt=0,lastVerify=0;
    bool failed=false; Entity failedCar{};
    bool api=false,finalApi=false,forwardApi=false;
    Visibility visibility{};
    int status=0; // 0 off, 1 not eligible, 2 await first person, 3 pose rejected, 4 active, 5 validation failed, 6 missing API, 7 F7 grace
    static bool finite(Vector3 a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
    static float dist2(Vector3 a,Vector3 b){float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return x*x+y*y+z*z;}
    bool init(){
        api=true;
        for(uint64_t h:{0x15B993B9A8320786ull,0x2802AEBAB1981F49ull,0x89B028FBEAC52BA8ull,0x13D4BE90ACAD1FDAull,0xF467A691A6ACDFDFull,0x311391AF095691A5ull,0xA7D6A859FDAD2D4Aull,0x3AC92C60BBEA0759ull,0xE391F2AC5DB3E2CBull,0x1B6BD1B0CCD7EE98ull,0x9EC7FF3778D6A435ull,0x611B6219061182BEull,0x77262BD6D89991A6ull,0xF52878E69C20597Eull,0x3CD34B701F635079ull,0xD3651963B68394E5ull,0x4F1ED7B7E7660CD7ull,0xBF1794B1E83F8039ull})
            if(!nativeExists(h))api=false;
        finalApi=nativeExists(0x7A22D9359FD97A42ull)&&nativeExists(0xE1AF7095FB508868ull);
        forwardApi=nativeExists(0xA44F6468DBED263Full);
        visibility.init();
        return api;
    }
    const char* stateName()const{
        switch(status){case 0:return "OFF / stock";case 1:return "Waiting for active driver";case 2:return "Press F7 for first person";case 3:return "Waiting for valid forward view";case 4:return "LIVE / adjusted cockpit";case 5:return "Restored stock: toggle OFF/ON to retry";case 6:return "Camera API unavailable";case 7:return "F7: waiting for stock camera";default:return "?";}
    }
    bool owns(Entity v,uint64_t now) const {return handle>0&&owner==v&&CAM::DOES_CAM_EXIST(handle)&&(now-started<350||CAM::IS_CAM_RENDERING(handle));}
    void stop(){
        visibility.restore();
        if(handle>0){
            if(CAM::DOES_CAM_EXIST(handle)){
                if(CAM::IS_CAM_RENDERING(handle)||GetTickCount64()-started<350)CAM::RENDER_SCRIPT_CAMS(FALSE,FALSE,0,TRUE,FALSE,0);
                CAM::SET_CAM_ACTIVE(handle,FALSE);CAM::DESTROY_CAM(handle,FALSE);
            }
            modLog("UDI cockpit: released script camera");
        }
        handle=0;owner={};lookYaw=0;lastTick=0;lastVerify=0;requestedFov=renderedFov=poseError=0;
    }
    void fail(Entity v){stop();failed=true;failedCar=v;status=5;modLog("UDI cockpit: native camera validation failed; stock camera restored");}
    void f7(uint64_t now){if(!api)return;stop();failed=false;reacquireAt=now+750;status=7;}
    void step(bool enabled,bool permit,Entity v,uint64_t now,float height,float distance,bool customFov,int horizontal,int tilt,int look,bool hidePlayer,const udihead::Pose& headPose,Hash cameraHash){
        if(!api){status=6;return;}
        if(!enabled){stop();failed=false;status=0;return;}
        if(!permit||!v.valid()){stop();status=1;return;}
        if(now<reacquireAt){status=7;return;}
        if(failed&&v==failedCar){status=5;return;}
        if(failed&&v!=failedCar)failed=false;
        if(handle&&owner!=v)stop();
        bool created=false;
        if(!handle){
            if(!CAM::IS_GAMEPLAY_CAM_RENDERING()){status=2;return;}
            if(look){status=3;return;}
            auto eye=CAM::GET_GAMEPLAY_CAM_COORD(),rot=CAM::GET_GAMEPLAY_CAM_ROT(2);
            const auto vehicleRot=ENTITY::GET_ENTITY_ROTATION(v,2);
            const auto head=PED::GET_PED_BONE_COORDS(PLAYER::PLAYER_PED_ID(),21030,Vector3{});
            const bool first=CAM::IS_FIRST_PERSON_CAMERA_ACTIVE(TRUE,TRUE,TRUE)!=0;
            if(!finite(head)||!finite(vehicleRot)){status=3;return;}
            fov=CAM::GET_GAMEPLAY_CAM_FOV();
            const float maxEye=first?1.f:.20f;
            if(finalApi){
                const auto fe=CAM::GET_FINAL_RENDERED_CAM_COORD(),fr=CAM::GET_FINAL_RENDERED_CAM_ROT(2);
                const float ff=CAM::GET_FINAL_RENDERED_CAM_FOV();
                // Final rendered pose wins when it is demonstrably in the cabin.
                if(finite(fe)&&finite(fr)&&cabmath::validFov(ff)&&dist2(fe,head)<=maxEye){eye=fe;rot=fr;fov=ff;}
                else if(finite(fe)&&dist2(fe,head)>maxEye){status=2;return;}
            }
            if(!finite(eye)||!finite(rot)||!cabmath::validFov(fov)){status=3;return;}
            if(dist2(eye,head)>maxEye){status=2;return;}
            rotationUnit=cabmath::rad;
            if(forwardApi){
                auto forward=ENTITY::GET_ENTITY_FORWARD_VECTOR(v);
                if(finite(forward))rotationUnit=cabmath::rotationUnit(vehicleRot.z,vehicleRot.x,vehicleRot.y,forward.x,forward.y);
            }
            const float full=360.f*rotationUnit;
            angle={};angle.x=cabmath::wrap(rot.x-vehicleRot.x,full);angle.y=cabmath::wrap(rot.y-vehicleRot.y,full);angle.z=cabmath::wrap(rot.z-vehicleRot.z,full);
            if(std::abs(angle.z)>40.f*rotationUnit||std::abs(angle.x)>45.f*rotationUnit){status=3;return;}
            anchor=ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(v,eye);
            if(!finite(anchor)||dist2(anchor,Vector3{})>64.f){status=3;return;}
            handle=CAM::CREATE_CAMERA(cameraHash,FALSE);
            if(handle<=0||!CAM::DOES_CAM_EXIST(handle)){fail(v);return;}
            owner=v;started=lastTick=now;created=true;
            char b[200];snprintf(b,sizeof b,"UDI cockpit21: first-person anchor %.3f %.3f %.3f | stock FOV %.4f | rotation %s",anchor.x,anchor.y,anchor.z,fov,rotationUnit==1.f?"deg":"rad");modLog(b);
        }
        if(!CAM::DOES_CAM_EXIST(handle)){fail(v);return;}
        if(!created&&now-started>400&&!CAM::IS_CAM_RENDERING(handle)){fail(v);return;}
        status=4;
        const auto vr=ENTITY::GET_ENTITY_ROTATION(v,2);
        Vector3 local=anchor;local.x+=headPose.x;local.y+=distance+headPose.z;local.z+=height+headPose.y;
        auto world=ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(v,local);
        const float dt=float(now-lastTick)*.001f;lastTick=now;
        lookYaw=cabmath::smoothLook(lookYaw,cabmath::lookTarget(look),dt);
        const float trackingYawWeight=1.f-std::clamp(std::abs(lookYaw)/85.f,0.f,1.f);
        Vector3 rotation=vr;rotation.x+=angle.x+(float(tilt)+headPose.pitch)*rotationUnit;
        rotation.y+=angle.y+headPose.roll*rotationUnit;
        rotation.z+=angle.z+(lookYaw+headPose.yaw*trackingYawWeight)*rotationUnit;
        requestedFov=cabmath::fov(fov,customFov,horizontal);
        if(!finite(world)||!finite(rotation)||!cabmath::validFov(requestedFov)){fail(v);return;}
        // Validate the previous frame before writing the new pose, allowing fast-moving cars.
        if(!created&&now-started>500&&now-lastVerify>=250){
            const auto actual=CAM::GET_FINAL_RENDERED_CAM_COORD();
            poseError=finite(actual)?std::sqrt(dist2(actual,world)):-1.f;
            renderedFov=finalApi?CAM::GET_FINAL_RENDERED_CAM_FOV():0.f;
            // Rendering ownership is checked each frame; generous position tolerance for motion/latency.
            if(poseError<0.f||poseError>5.f){fail(v);return;}
            lastVerify=now;
        }
        CAM::SET_CAM_COORD(handle,world,FALSE);CAM::SET_CAM_ROT(handle,rotation,2,FALSE);CAM::SET_CAM_FOV(handle,requestedFov);
        if(created){CAM::SET_CAM_ACTIVE(handle,TRUE);CAM::RENDER_SCRIPT_CAMS(TRUE,FALSE,0,TRUE,FALSE,0);}
        visibility.step(hidePlayer&&CAM::IS_CAM_RENDERING(handle),PLAYER::PLAYER_PED_ID());
    }
};
}
