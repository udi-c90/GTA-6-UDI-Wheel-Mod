#pragma once
// Build-specific component layout verified against Kerosene MIT research and ViceHook fields.
// See THIRD_PARTY_KEROSENE.txt. No dependency on Kerosene runtime or disk patch.
#include "main.h"
#include "TransmissionLogic.h"
#include "NativeClutch091.h"
#include <cstring>
namespace udiBox {
struct Snapshot {
    Entity entity{};uintptr_t address=0,control=0,engine=0;uint32_t ecs=0;
    int count=0,first=0,reverse=-1,now=0,target=0,lo=0,hi=0,clutchType=-1;bool cvt=false;
    float idle=800,redline=0,finalDrive=0,ratio[16]{},clutchA=0,clutchB=0;
    unsigned char open=0;
    int logical(int x) const {return x==reverse&&reverse>=0?-1:x>=first&&x<count?x-first+1:0;}
    int physical(int x) const {return x==-1?reverse:x>=1&&x<=count-first?first+x-1:-1;}
};
inline uintptr_t image=0;
inline bool layoutOK=false;
template<typename T> bool get(uintptr_t p,size_t off,T& v){return p>=0x10000&&memRead(reinterpret_cast<void*>(p+off),&v,sizeof v);}
template<typename T> bool put(uintptr_t p,size_t off,T v){return p>=0x10000&&memWrite(reinterpret_cast<void*>(p+off),&v,sizeof v);}
inline bool sig(uintptr_t address,const unsigned char* expected,size_t n){unsigned char actual[32]{};return n<=sizeof actual&&memRead(reinterpret_cast<void*>(address),actual,n)&&!memcmp(expected,actual,n);}
inline bool init(){
    if(getGameVersion()!=1794606036u||!(image=reinterpret_cast<uintptr_t>(getGameBase())))return false;
    const unsigned char vehicle[]={0x56,0x48,0x83,0xEC,0x20,0xE8,0x76,0x22,0x70,0xFF,0x48,0x85,0xC0};
    const unsigned char type[]={0xBA,0xA9,0xAA,0x20,0xF8,0x48,0x89,0xF1,0xFF,0x50,0x08};
    const unsigned char component[]={0x89,0xC8,0x25,0,0,0x3E,0,0x3D,0,0,4,0,0x75,0x3A,0x81,0xE1};
    const unsigned char stock[]={0xE8,0x6B,0x0D,0,0};
    const unsigned char channel[]={0x48,0x83,0xEC,0x38,0x8B,0x44,0x24,0x60,0x4D,0x8B,0x10,0x4C,0x8D,0x44,0x24,0x30};
    return layoutOK=sig(image+0xD35050,vehicle,sizeof vehicle)&&sig(image+0xD35065,type,sizeof type)&&
        sig(image+0x5056860,component,sizeof component)&&sig(image+0x5198B80,stock,sizeof stock)&&sig(image+0x4EC2D10,component,sizeof component)&&sig(image+0x50572A0,component,sizeof component)&&sig(image+0x5299A50,channel,sizeof channel);
}
inline uintptr_t vehicleAddress(Entity e){
    if(!layoutOK||!e.valid())return 0;
    __try{return reinterpret_cast<uintptr_t(*)(const Entity*)>(image+0xD35050)(&e);}
    __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
inline uintptr_t boxAddress(uint32_t ecs){
    if(!layoutOK||!ecs)return 0;
    __try{uintptr_t a=reinterpret_cast<uintptr_t(*)(uint32_t)>(image+0x5056860)(ecs);return a>=0x10000?a+0x10:0;}
    __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
inline uintptr_t resolve(uint32_t ecs,uintptr_t rva){
    if(!layoutOK||!ecs)return 0;
    __try {return reinterpret_cast<uintptr_t(*)(uint32_t)>(image+rva)(ecs);}
    __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
inline bool signedThrottle(const Snapshot& s,float value,int ms=55){
    if(!layoutOK||!std::isfinite(value)||value< -1.f||value>1.f||s.control<0x10000||resolve(s.ecs,0x4EC2D10)!=s.control)return false;
    float args[2]={value,0};
    __try {reinterpret_cast<int64_t(*)(uintptr_t,uint64_t,const float*,int,int)>(image+0x5299A50)(s.control,0xEA0151DC00000000ull,args,1,std::clamp(ms,1,150));return true;}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline bool probe(Entity e,Snapshot& s){
    s={};s.entity=e;uintptr_t obj=vehicleAddress(e);
    if(!get(obj,0x9C,s.ecs)||!(s.address=boxAddress(s.ecs)))return false;
    s.control=resolve(s.ecs,0x4EC2D10);uintptr_t engineComponent=resolve(s.ecs,0x50572A0);
    float idleRad=0,redRad=0,actualRad=0;
    if(s.control<0x10000||!get(engineComponent,0xF0,s.engine)||!get(s.engine,0x74,idleRad)||!get(s.engine,0x70,redRad)||!get(s.engine,0x34,actualRad))return false;
    s.idle=idleRad*9.549296586f;s.redline=redRad*9.549296586f;
    if(!std::isfinite(s.redline)||s.redline<1000||s.redline>25000||!std::isfinite(actualRad)||actualRad<0||actualRad>4200)return false;
    if(!std::isfinite(s.idle)||s.idle<300||s.idle>s.redline*.6f)s.idle=std::min(850.f,s.redline*.4f);
    auto b=s.address;unsigned char cv=0;uintptr_t arr=0;
    if(!get(b,0xD4,s.count)||!get(b,0xE8,s.first)||!get(b,0xE4,s.reverse)||!get(b,0xC4,s.now)||!get(b,0xCC,s.target)||
       !get(b,0xDC,s.lo)||!get(b,0xD8,s.hi)||!get(b,0xF5,cv)||!get(b,0x78,s.finalDrive)||!get(b,0x28,arr)||
       !get(b,0x58,s.clutchA)||!get(b,0x60,s.clutchB)||!get(b,0x6C,s.open))return false;
    s.cvt=cv!=0;
    if(!get(b,0x50,s.clutchType))s.clutchType=-1;
    if(s.count<2||s.count>16||s.first<0||s.first>=s.count||s.reverse< -1||s.reverse>=s.first||s.now<0||s.now>=s.count||
       s.lo<0||s.hi<s.lo||s.hi>=s.count||s.cvt||!std::isfinite(s.finalDrive)||s.finalDrive<.0001f||s.finalDrive>200||
       !std::isfinite(s.clutchA)||!std::isfinite(s.clutchB)||s.clutchA<-.01f||s.clutchA>1.01f||s.clutchB<-.01f||s.clutchB>1.01f||s.open>1)return false;
    for(int k=0;k<s.count;k++){if(!get(arr,k*4,s.ratio[k])||!std::isfinite(s.ratio[k])||std::abs(s.ratio[k])>100)return false;}
    for(int k=s.first;k<s.count;k++)if(s.ratio[k]<=.0001f)return false;
    // Independent SDK field comparison: refuse an address that is not this vehicle's gearbox.
    double n=0;
    if(!gameFieldGet(e,"vehicle.gearbox.gear_count",&n)||n!=s.count||
       !gameFieldGet(e,"vehicle.gearbox.first_forward_gear",&n)||n!=s.first||
       !gameFieldGet(e,"vehicle.gearbox.reverse_gear",&n)||n!=s.reverse||
       !gameFieldGet(e,"vehicle.gearbox.current_gear",&n)||n<0||n>=s.count)return false;
    if(!gameFieldGet(e,"vehicle.engine.speed",&n)||!std::isfinite(n)||std::abs(n-actualRad)>100.f)return false;
    return true;
}
struct Session{
    Snapshot original{};bool owned=false,clutchTouched=false,nativeClutchTouched=false;bool clutchReadbackOK=false;
    bool same(const Snapshot& s)const{return owned&&s.entity==original.entity&&s.address==original.address&&s.ecs==original.ecs&&s.count==original.count&&s.first==original.first&&s.reverse==original.reverse&&s.control==original.control&&s.engine==original.engine;}
    bool release(){
        if(!owned)return true;
        uint32_t ecs=0;int count=0,first=0,reverse=-2,hi=0;
        uintptr_t obj=vehicleAddress(original.entity),b=original.address;
        bool ok=get(obj,0x9C,ecs)&&ecs==original.ecs&&boxAddress(ecs)==b&&
            get(b,0xD4,count)&&get(b,0xE8,first)&&get(b,0xE4,reverse)&&get(b,0xD8,hi)&&
            count==original.count&&first==original.first&&reverse==original.reverse;
        if(ok){
            if(original.lo>hi)ok=put(b,0xD8,original.hi)&&put(b,0xDC,original.lo);
            else ok=put(b,0xDC,original.lo)&&put(b,0xD8,original.hi);
            if(clutchTouched){bool c=put(b,0x58,1.f)&&put(b,0x60,1.f)&&put(b,0x6C,static_cast<unsigned char>(0));ok=c&&ok;}
            if(nativeClutchTouched)ok=put(b,0x54,1.f)&&ok;}
        owned=clutchTouched=nativeClutchTouched=false;original={};return ok;
    }
    bool apply(const Snapshot& s,const uditrans::Command& c,bool physicalRevAllowed=false,bool nativeClutch=false){
        clutchReadbackOK=false;
        if(owned&&!same(s))return false;
        if(!owned){original=s;owned=true;}
        auto b=s.address;
        bool neutral=c.selection==uditrans::Neutral||c.selection==uditrans::Parking;
        bool sync=false;
        if(neutral){
            // Return the previous forced range while the driveline is open.
            if(original.lo>s.hi){if(!put(b,0xD8,original.hi)||!put(b,0xDC,original.lo))return false;}
            else if(!put(b,0xDC,original.lo)||!put(b,0xD8,original.hi))return false;
        }else{
            int low=s.physical(c.low),high=s.physical(c.high);
            if(low<0||high<low||high>=s.count)return false;
            int target=c.gear?s.physical(c.gear):std::clamp(s.now,low,high);
            if(target<low||target>high)return false;
            float ratio=s.ratio[target]*s.finalDrive;
            if(!std::isfinite(ratio)||std::abs(ratio)<.0001f||std::abs(ratio)>1000)return false;
            if(low>s.hi){if(!put(b,0xD8,high)||!put(b,0xDC,low))return false;}
            else {if(s.lo!=low&&!put(b,0xDC,low))return false;if(s.hi!=high&&!put(b,0xD8,high))return false;}
            if(s.now!=target){sync=true;if(!put(b,0xC4,target)||!put(b,0xCC,target)||!put(b,0x70,0.f)||!put(b,0x84,ratio))return false;}
            else if(s.target<low||s.target>high){if(!put(b,0xCC,target)||!put(b,0x70,0.f))return false;}
        }
        // Alpha10: experimental proportional engagement; renew only when owned, or hand back to stock.
        float engagement=neutral?0.f:std::clamp(c.engagement,0.f,1.f);
        if(nativeClutch)engagement=udiClutch091::normalized(engagement);
        unsigned char open=(nativeClutch?udiClutch091::slipping(engagement):engagement<=.005f)?1:0;
        if(nativeClutchTouched&&!nativeClutch){if(!put(b,0x54,1.f))return false;nativeClutchTouched=false;}
        if(nativeClutch)nativeClutchTouched=true;
        if(neutral||c.ownClutch||clutchTouched||sync){
            if(!put(b,0x58,engagement)||!put(b,0x60,engagement)||!put(b,0x6C,open))return false;
            clutchTouched=neutral||c.ownClutch;
            float a=0,bb=0;unsigned char isOpen=0;
            clutchReadbackOK=get(b,0x58,a)&&get(b,0x60,bb)&&get(b,0x6C,isOpen)&&
                std::abs(a-engagement)<=.015f&&std::abs(bb-engagement)<=.015f&&isOpen==open;
        }
        if(c.rev>=0&&physicalRevAllowed&&c.ownClutch&&engagement<=.005f&&clutchReadbackOK){uintptr_t engine=0;
            if(!std::isfinite(c.rev)||c.rev>s.redline||!get(resolve(s.ecs,0x50572A0),0xF0,engine)||engine!=s.engine||!put(engine,0x34,c.rev/9.549296586f))return false;
        }
        return true;
    }
};
}
