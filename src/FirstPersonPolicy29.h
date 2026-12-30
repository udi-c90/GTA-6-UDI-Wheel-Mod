#pragma once
#include <algorithm>
#include <cmath>
namespace udi29 {
struct FirstPersonPolicy {
    bool latched=false;int reason=0;float limit=.45f;
    void clear(){latched=false;reason=0;limit=.45f;}
    bool accept(bool rendering,bool transitioning,bool flag,bool valid,float distance,float speed){
        if(!rendering||transitioning||!valid){clear();reason=!rendering?5:transitioning?6:7;return false;}
        if(flag){latched=true;reason=1;return true;}
        if(std::isfinite(distance)&&distance<=.45f){latched=true;reason=2;return true;}
        limit=latched&&speed>=14.f?.45f+std::min(speed*.07f,2.f):.45f;
        if(latched&&std::isfinite(distance)&&distance<=limit){reason=3;return true;}
        latched=false;reason=4;return false;
    }
};
}
