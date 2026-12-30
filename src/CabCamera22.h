#pragma once
#include "Paths31.h"
#include "CockpitMath20.h"
#include "HeadTracking21.h"
#include "CabVisibility21.h"
#include "CameraMath22.h"
namespace cabcam {
struct Camera {
    int handle=0;Entity owner{},ownerPed{},lastCab{};
    Vector3 anchor{},angle{},headDelta{},lastOffset{},lastWorld{},lastAppliedRot{},footBaseRot{};
    float fov=0,rotationUnit=cabmath::rad,lookYaw=0,requestedFov=0,renderedFov=0,poseError=0,attachmentError=0;
    uint64_t started=0,lastTick=0,reacquireAt=0,lastVerify=0,lastRender=0,lossSince=0;
    uint64_t switches=0,renderLosses=0,fallbacks=0;
    bool failed=false;Entity failedCar{};
    bool api=false,finalApi=false,forwardApi=false,attachEntityApi=false,attachBoneApi=false,coordApi=false;
    bool foot=false,autoPrevious=false,anchorFromFile=false,haveLastOffset=false,haveLastWorld=false,haveAppliedRot=false;
    bool boneFallback=false,entityFallback=false;
    int attachment=0,boneIndex=-1,badPose=0,status=0; // 0 world, 1 entity, 2 ped bone
    cam22::ViewLatch cabinLatch{},footLatch{};
    Visibility visibility{};
    static constexpr int headId=21030;
    static constexpr const wchar_t* anchorFile=udipath31::anchors;
    static cam22::P p(Vector3 a){return {a.x,a.y,a.z};}
    static Vector3 v(cam22::P a){Vector3 b{};b.x=a.x;b.y=a.y;b.z=a.z;return b;}
    static bool finite(Vector3 a){return cam22::finite(p(a));}
    static float dist2(Vector3 a,Vector3 b){auto d=cam22::sub(p(a),p(b));return cam22::dot(d,d);}
    static Vector3 add(Vector3 a,Vector3 b){return v(cam22::add(p(a),p(b)));}
    static Vector3 sub(Vector3 a,Vector3 b){return v(cam22::sub(p(a),p(b)));}
    bool init(){
        api=true;
        for(uint64_t h:{0x15B993B9A8320786ull,0x2802AEBAB1981F49ull,0x89B028FBEAC52BA8ull,0x13D4BE90ACAD1FDAull,0xF467A691A6ACDFDFull,0x311391AF095691A5ull,0xA7D6A859FDAD2D4Aull,0x3AC92C60BBEA0759ull,0xE391F2AC5DB3E2CBull,0x1B6BD1B0CCD7EE98ull,0x9EC7FF3778D6A435ull,0x611B6219061182BEull,0x77262BD6D89991A6ull,0xF52878E69C20597Eull,0x3CD34B701F635079ull,0xD3651963B68394E5ull,0x4F1ED7B7E7660CD7ull,0xBF1794B1E83F8039ull})
            if(!nativeExists(h))api=false;
        finalApi=nativeExists(0x7A22D9359FD97A42ull)&&nativeExists(0xE1AF7095FB508868ull);
        forwardApi=nativeExists(0xA44F6468DBED263Full);
        coordApi=nativeExists(0xD560FCBB94ED0EE3ull);
        attachEntityApi=nativeExists(0x904F5A6D023F2080ull)&&nativeExists(0x14AA6AA9FA4BE224ull);
        attachBoneApi=nativeExists(0xB3FCDB35203E1B5Bull)&&nativeExists(0x41A551CEC0BD72F7ull)&&nativeExists(0x14AA6AA9FA4BE224ull);
        visibility.init();return api;
    }
    const char* stateName()const{
        switch(status){case 0:return "OFF / stock";case 1:return "Waiting for eligible driver / first person";case 2:return "Stock view - F7 for first person";case 3:return "Waiting for valid eye position";case 4:return foot?"LIVE / first person on foot":"LIVE / saved cockpit";case 5:return "Restored stock: toggle OFF/ON to retry";case 6:return "Camera API unavailable";case 7:return "F7: stock view selected";default:return "?";}
    }
    bool owns(Entity target,uint64_t now) const{
        return handle>0&&!foot&&owner==target&&CAM::DOES_CAM_EXIST(handle)&&
            (now-started<350||CAM::IS_CAM_RENDERING(handle)||(lastRender&&now-lastRender<130));
    }
    bool readAnchor(uint64_t model,Vector3& result,float& stock){
        if(!model)return false;
        wchar_t section[32];swprintf_s(section,L"car_%016llX",(unsigned long long)model);
        int x=int(GetPrivateProfileIntW(section,L"x_mm",99999,anchorFile)),y=int(GetPrivateProfileIntW(section,L"y_mm",99999,anchorFile)),z=int(GetPrivateProfileIntW(section,L"z_mm",99999,anchorFile));
        int a=int(GetPrivateProfileIntW(section,L"fov_milli",54735,anchorFile));
        if(x==99999||y==99999||z==99999)return false;
        result=v({x*.001f,y*.001f,z*.001f});stock=a*.001f;
        return cam22::localValid(p(result))&&cabmath::validFov(stock);
    }
    void writeAnchor(uint64_t model,Vector3 result,float stock){
        if(!model||!cam22::localValid(p(result))||!cabmath::validFov(stock))return;
        wchar_t section[32],buf[32];swprintf_s(section,L"car_%016llX",(unsigned long long)model);
        const wchar_t* keys[]={L"x_mm",L"y_mm",L"z_mm",L"fov_milli"};
        const float values[]={result.x,result.y,result.z,stock};
        bool ok=true;for(int i=0;i<4;i++){swprintf_s(buf,L"%d",int(std::lround(values[i]*1000.f)));ok=WritePrivateProfileStringW(section,keys[i],buf,anchorFile)&&ok;}
        if(!ok)modLog("UDI camera22: anchor profile save failed");
    }
    void stop(){
        visibility.restore();
        if(handle>0){
            if(CAM::DOES_CAM_EXIST(handle)){
                if(CAM::IS_CAM_RENDERING(handle)||GetTickCount64()-started<350)CAM::RENDER_SCRIPT_CAMS(FALSE,FALSE,0,TRUE,FALSE,0);
                CAM::SET_CAM_ACTIVE(handle,FALSE);CAM::DESTROY_CAM(handle,FALSE);
            }
            modLog("UDI camera22: released script camera");
        }
        handle=0;owner={};ownerPed={};foot=false;lookYaw=0;lastTick=lastVerify=lastRender=lossSince=0;
        requestedFov=renderedFov=poseError=attachmentError=0;attachment=0;haveLastOffset=haveLastWorld=haveAppliedRot=false;badPose=0;boneFallback=entityFallback=false;
    }
    void fail(Entity target){stop();failed=true;failedCar=target;status=5;modLog("UDI camera22: native validation failed; stock camera restored");}
    bool firstPerson(Vector3 head,Vector3& eye,Vector3& rot,float& stock){
        if(!CAM::IS_GAMEPLAY_CAM_RENDERING()||!finite(head))return false;
        eye=CAM::GET_GAMEPLAY_CAM_COORD();rot=CAM::GET_GAMEPLAY_CAM_ROT(2);stock=CAM::GET_GAMEPLAY_CAM_FOV();
        bool flag=CAM::IS_FIRST_PERSON_CAMERA_ACTIVE(TRUE,TRUE,TRUE)!=0;
        const float limit=flag?1.f:.20f;
        if(finalApi){
            auto e=CAM::GET_FINAL_RENDERED_CAM_COORD(),r=CAM::GET_FINAL_RENDERED_CAM_ROT(2);auto f=CAM::GET_FINAL_RENDERED_CAM_FOV();
            if(finite(e)&&finite(r)&&cabmath::validFov(f)&&dist2(e,head)<=limit){eye=e;rot=r;stock=f;}
            else if(finite(e)&&dist2(e,head)>limit)return false;
        }
        return finite(eye)&&finite(rot)&&cabmath::validFov(stock)&&dist2(eye,head)<=limit;
    }
    bool boneOffset(Entity ped,Vector3 head,Vector3 world,Vector3& out){
        if(!attachBoneApi||boneIndex<0||boneIndex>2048)return false;
        auto dx=v({.1f,0,0}),dy=v({0,.1f,0}),dz=v({0,0,.1f});
        auto bx=cam22::sub(p(PED::GET_PED_BONE_COORDS(ped,headId,dx)),p(head));
        auto by=cam22::sub(p(PED::GET_PED_BONE_COORDS(ped,headId,dy)),p(head));
        auto bz=cam22::sub(p(PED::GET_PED_BONE_COORDS(ped,headId,dz)),p(head));
        if(!cam22::basisValid(bx,by,bz))return false;
        out=v(cam22::toBone(cam22::sub(p(world),p(head)),bx,by,bz));
        return finite(out)&&dist2(out,Vector3{})<2.f;
    }
    void setPosition(Entity target,Entity ped,Vector3 local,Vector3 world,Vector3 head,bool follow){
        Vector3 off{};int wanted=0;
        if(follow&&!boneFallback&&boneOffset(ped,head,world,off))wanted=2;
        else if(attachEntityApi&&!entityFallback){wanted=1;off=local;}
        if(wanted!=attachment){
            if(attachment&&((attachEntityApi||attachBoneApi)))CAM::DETACH_CAM(handle);
            attachment=wanted;haveLastOffset=false;badPose=0;lastVerify=GetTickCount64();++switches;
        }
        if(!attachment){CAM::SET_CAM_COORD(handle,world,FALSE);return;}
        if(!haveLastOffset||dist2(off,lastOffset)>.000001f){
            if(attachment==2)CAM::ATTACH_CAM_TO_PED_BONE(handle,ped,boneIndex,off,TRUE);
            else CAM::ATTACH_CAM_TO_ENTITY(handle,target,off,TRUE);
            lastOffset=off;haveLastOffset=true;
        }
    }
    void step(bool enableCab,bool automatic,bool followHead,bool permitCab,bool actualFoot,bool permitFoot,bool f7Key,Entity car,Entity ped,uint64_t model,uint64_t now,float height,float distance,bool customFov,int horizontal,int tilt,int look,bool hidePlayer,const udihead::Pose& hp,float speed,Hash cameraHash){
        if(!api){status=6;return;}
        if(permitCab&&car!=lastCab){lastCab=car;cabinLatch.newContext();footLatch.newContext();failed=false;}
        if(actualFoot&&lastCab.valid()){lastCab={};cabinLatch.newContext();footLatch.newContext();failed=false;}
        if(automatic!=autoPrevious){autoPrevious=automatic;cabinLatch.newContext();failed=false;}
        if(!enableCab){cabinLatch.newContext();if(handle&&!foot)stop();if(!permitFoot)failed=false;}
        if(f7Key){
            if(permitCab&&enableCab){
                if(automatic){cabinLatch.f7(handle>0&&!foot);stop();reacquireAt=now;failed=false;}
                else {stop();reacquireAt=now+120;failed=false;}
            }else if(actualFoot&&permitFoot){footLatch.blocked=handle>0&&foot;stop();reacquireAt=now+120;failed=false;}
        }
        const bool cab=enableCab&&permitCab;
        const bool onFoot=!cab&&permitFoot;
        if(!cab&&!onFoot){stop();if(actualFoot&&!permitFoot)failed=false;status=enableCab?1:0;return;}
        Entity target=cab?car:ped;
        if(!target.valid()||!ped.valid()){stop();status=1;return;}
        if(failed&&target==failedCar){status=5;return;}
        if(failed&&target!=failedCar)failed=false;
        if(handle&&(owner!=target||ownerPed!=ped||foot!=onFoot))stop();
        if(cab&&automatic&&cabinLatch.blocked){stop();status=7;return;}
        if(now<reacquireAt){status=7;return;}
        const auto head=PED::GET_PED_BONE_COORDS(ped,headId,Vector3{});
        auto vr=ENTITY::GET_ENTITY_ROTATION(target,2);
        if(!finite(head)||!finite(vr)){if(handle)fail(target);else status=3;return;}
        bool created=false;
        if(!handle){
            if(!CAM::IS_GAMEPLAY_CAM_RENDERING()){status=2;return;}
            Vector3 eye{},rot{};float stock=0;
            const bool first=firstPerson(head,eye,rot,stock);
            if(onFoot&&footLatch.blocked){
                if(!first)footLatch.newContext();
                status=2;return;
            }
            if((onFoot||!automatic)&&(!first||look)){status=2;return;}
            rotationUnit=cabmath::rad;
            if(forwardApi){auto forward=ENTITY::GET_ENTITY_FORWARD_VECTOR(target);if(finite(forward))rotationUnit=cabmath::rotationUnit(vr.z,vr.x,vr.y,forward.x,forward.y);}
            const auto hl=ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(target,head);
            if(!cam22::localValid(p(hl))){status=3;return;}
            anchorFromFile=cab&&readAnchor(model,anchor,fov);
            if(!anchorFromFile){
                // First capture: actual stock eye if valid; otherwise place neutral eye just in front of head.
                anchor=first?ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(target,eye):add(hl,v({0,.075f,.035f}));
                const auto raw=CAM::GET_GAMEPLAY_CAM_FOV();
                fov=first?stock:(cabmath::validFov(raw)&&raw<=3.1f?54.7354f*cabmath::rad:54.7354f);
                if(cab)writeAnchor(model,anchor,fov);
            }
            if(!cam22::localValid(p(anchor))||!cabmath::validFov(fov)){status=3;return;}
            headDelta=sub(anchor,hl);
            // Old saved anchors that differ greatly from a moving animation use a neutral eye offset;
            // fixed seat mode always retains the exact cached position.
            if(dist2(headDelta,Vector3{})>.36f)headDelta=v({0,.075f,.035f});
            angle={};footBaseRot=first?rot:vr;
            if(!cab&&first)fov=stock;
            boneIndex=attachBoneApi?PED::GET_PED_BONE_INDEX(ped,headId):-1;
            handle=CAM::CREATE_CAMERA(cameraHash,FALSE);
            if(handle<=0||!CAM::DOES_CAM_EXIST(handle)){fail(target);return;}
            owner=target;ownerPed=ped;foot=onFoot;started=lastTick=lastRender=now;created=true;
            char b[220];snprintf(b,sizeof b,"UDI camera22: %s anchor %.3f %.3f %.3f FOV %.4f cached=%d bone=%d",foot?"foot":"cockpit",anchor.x,anchor.y,anchor.z,fov,anchorFromFile,boneIndex);modLog(b);
        }
        if(!CAM::DOES_CAM_EXIST(handle)){fail(target);return;}
        const bool rendering=CAM::IS_CAM_RENDERING(handle)!=0;
        if(rendering){lastRender=now;lossSince=0;}
        else if(!created&&now-started>350){
            if(!lossSince){lossSince=now;++renderLosses;}
            if(now-lossSince>150){stop();reacquireAt=now+150;status=2;modLog("UDI camera22: lost rendering ownership; released");return;}
        }
        status=4;
        const float dt=float(now-lastTick)*.001f;lastTick=now;
        lookYaw=cabmath::smoothLook(lookYaw,cabmath::lookTarget(cab?look:0),dt);
        const bool follow=onFoot||followHead;
        Vector3 base=anchor;
        if(follow){
            const auto hl=ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(target,head);
            if(cam22::localValid(p(hl)))base=add(hl,headDelta);
        }
        Vector3 local=v(cam22::seat(p(base),cab?height:0.f,cab?distance:0.f,{hp.x,hp.y,hp.z}));
        auto world=ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(target,local);
        Vector3 rotation=vr;
        if(onFoot){
            // Preserve stock relative look/mouse heading; do not feed a scripted result back into itself.
            auto gr=CAM::GET_GAMEPLAY_CAM_ROT(2);
            if(finite(gr)&&(!haveAppliedRot||dist2(gr,lastAppliedRot)>.00001f||
                (std::abs(hp.yaw)+std::abs(hp.pitch)+std::abs(hp.roll)<.01f)))footBaseRot=gr;
            rotation=footBaseRot;
        }
        const float trackingYawWeight=1.f-std::clamp(std::abs(lookYaw)/85.f,0.f,1.f);
        rotation.x+=(hp.pitch+float(cab?tilt:0))*rotationUnit;rotation.y+=hp.roll*rotationUnit;
        rotation.z+=(lookYaw+hp.yaw*trackingYawWeight)*rotationUnit;
        requestedFov=cabmath::fov(fov,cab&&customFov,horizontal);
        if(!finite(world)||!finite(rotation)||!cabmath::validFov(requestedFov)){fail(target);return;}
        // Validate position against both current and preceding frame. If an engine attachment is invalid,
        // switch to the next safe method without releasing/rendering a different camera.
        if(!created&&now-started>500&&now-lastVerify>=250){
            const auto actual=CAM::GET_FINAL_RENDERED_CAM_COORD();
            poseError=finite(actual)?cam22::error(p(actual),p(world),p(haveLastWorld?lastWorld:world)):-1.f;
            renderedFov=finalApi?CAM::GET_FINAL_RENDERED_CAM_FOV():0.f;
            attachmentError=poseError;
            if(coordApi){auto a=CAM::GET_CAM_COORD(handle);if(finite(a))attachmentError=poseError>=0.f?std::min(poseError,cam22::error(p(a),p(world),p(haveLastWorld?lastWorld:world))):cam22::error(p(a),p(world),p(haveLastWorld?lastWorld:world));}
            const float allowed=std::abs(speed)<.5f?.32f:1.75f;
            if(attachment&&(attachmentError<0.f||attachmentError>allowed)){++badPose;}else badPose=0;
            if(attachment&&badPose>=3){
                if(attachment==2)boneFallback=true;else entityFallback=true;
                ++fallbacks;badPose=0;modLog("UDI camera22: attachment validation fallback, same camera");
            }else if(!attachment&&(poseError<0.f||poseError>5.f)){fail(target);return;}
            lastVerify=now;
        }
        setPosition(target,ped,local,world,head,follow);
        CAM::SET_CAM_ROT(handle,rotation,2,FALSE);
        if(created||std::abs(requestedFov-renderedFov)>.0001f)CAM::SET_CAM_FOV(handle,requestedFov);
        lastWorld=world;haveLastWorld=true;lastAppliedRot=rotation;haveAppliedRot=true;
        if(created){CAM::SET_CAM_ACTIVE(handle,TRUE);CAM::RENDER_SCRIPT_CAMS(TRUE,FALSE,0,TRUE,FALSE,0);}
        // Never restore/hide repeatedly because IS_CAM_RENDERING briefly reports false.
        // Release owns restoration; keep visibility through a short ownership grace.
        visibility.step(hidePlayer&&(rendering||now-started<350||now-lastRender<150),ped);
    }
};
}
