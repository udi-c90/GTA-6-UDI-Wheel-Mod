#pragma once
namespace cabcam {
struct Camera {
    int handle=0; Entity owner{}; Vector3 anchor{},angle{}; float fov=0;
    uint64_t started=0; bool failed=false; Entity failedCar{};
    bool api=false;
    int status=0; // 0 off, 1 not eligible, 2 await first person, 3 pose rejected, 4 active, 5 validation failed, 6 missing API
    static bool finite(Vector3 a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
    static float dist2(Vector3 a,Vector3 b){float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return x*x+y*y+z*z;}
    bool init(){
        api=true;
        for(uint64_t h:{0x15B993B9A8320786ull,0x2802AEBAB1981F49ull,0x89B028FBEAC52BA8ull,0x13D4BE90ACAD1FDAull,0xF467A691A6ACDFDFull,0x311391AF095691A5ull,0xA7D6A859FDAD2D4Aull,0x3AC92C60BBEA0759ull,0xE391F2AC5DB3E2CBull,0x1B6BD1B0CCD7EE98ull,0x9EC7FF3778D6A435ull,0x611B6219061182BEull,0x77262BD6D89991A6ull,0xF52878E69C20597Eull,0x3CD34B701F635079ull,0xD3651963B68394E5ull,0x4F1ED7B7E7660CD7ull,0xBF1794B1E83F8039ull})
            if(!nativeExists(h))api=false;
        return api;
    }
    bool owns(Entity v,uint64_t now) const {return handle>0&&owner==v&&CAM::DOES_CAM_EXIST(handle)&&(now-started<350||CAM::IS_CAM_RENDERING(handle));}
    void stop(){
        if(handle>0){
            if(CAM::DOES_CAM_EXIST(handle)){
                if(CAM::IS_CAM_RENDERING(handle)||GetTickCount64()-started<350)CAM::RENDER_SCRIPT_CAMS(FALSE,FALSE,0,TRUE,FALSE,0);
                CAM::SET_CAM_ACTIVE(handle,FALSE);CAM::DESTROY_CAM(handle,FALSE);
            }
            modLog("UDI cockpit: released script camera");
        }
        handle=0;owner={};
    }
    void fail(Entity v){stop();failed=true;failedCar=v;status=5;modLog("UDI cockpit: native camera validation failed; stock camera restored");}
    void step(bool enabled,bool permit,Entity v,uint64_t now,float height,float distance,Hash cameraHash){
        if(!api){status=6;return;}
        if(!enabled){stop();failed=false;status=0;return;}
        if(!permit||!v.valid()){stop();status=1;return;}
        if(failed&&v==failedCar){status=5;return;}
        if(handle&&owner!=v)stop();
        if(!handle){
            if(!CAM::IS_GAMEPLAY_CAM_RENDERING()){status=2;return;}
            const auto eye=CAM::GET_GAMEPLAY_CAM_COORD(),rot=CAM::GET_GAMEPLAY_CAM_ROT(2),vehicleRot=ENTITY::GET_ENTITY_ROTATION(v,2);
            const auto head=PED::GET_PED_BONE_COORDS(PLAYER::PLAYER_PED_ID(),21030,Vector3{});
            const bool first=CAM::IS_FIRST_PERSON_CAMERA_ACTIVE(TRUE,TRUE,TRUE)!=0;
            if(!finite(eye)||!finite(rot)||!finite(vehicleRot)||!finite(head)){status=3;return;}
            // A close-to-head check also covers builds where the first-person flag omits vehicle interiors.
            if(dist2(eye,head)>(first?1.f:.20f)){status=2;return;}
            anchor=ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(v,eye);
            fov=CAM::GET_GAMEPLAY_CAM_FOV();
            if(!finite(anchor)||dist2(anchor,Vector3{})>16.f||!std::isfinite(fov)||fov<.25f||fov>140.f){status=3;return;}
            angle=Vector3{};angle.x=rot.x-vehicleRot.x;angle.y=rot.y-vehicleRot.y;angle.z=rot.z-vehicleRot.z;
            handle=CAM::CREATE_CAMERA(cameraHash,FALSE);
            if(handle<=0||!CAM::DOES_CAM_EXIST(handle)){fail(v);return;}
            owner=v;started=now;
            modLog("UDI cockpit: first-person anchor captured");
        }
        if(!CAM::DOES_CAM_EXIST(handle)){fail(v);return;}
        status=4;
        const auto vr=ENTITY::GET_ENTITY_ROTATION(v,2);
        Vector3 local=anchor;local.y+=distance;local.z+=height;
        auto world=ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(v,local);
        Vector3 rotation=vr;rotation.x+=angle.x;rotation.y+=angle.y;rotation.z+=angle.z;
        if(!finite(world)||!finite(rotation)){fail(v);return;}
        CAM::SET_CAM_COORD(handle,world,FALSE);CAM::SET_CAM_ROT(handle,rotation,2,FALSE);CAM::SET_CAM_FOV(handle,fov);
        if(now==started){CAM::SET_CAM_ACTIVE(handle,TRUE);CAM::RENDER_SCRIPT_CAMS(TRUE,FALSE,0,TRUE,FALSE,0);}
        if(now-started>400&&(!CAM::IS_CAM_RENDERING(handle)||dist2(CAM::GET_FINAL_RENDERED_CAM_COORD(),world)>1.f)){fail(v);}
    }
};
}
