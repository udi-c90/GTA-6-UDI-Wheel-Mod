#pragma once
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <cmath>
#include "TransmissionLogic.h"
namespace udi26 {
enum Mods {Ctrl=1,Alt=2,Shift=4};
struct Chord {int key,mods;};
constexpr Chord defaultMenu{'U',Ctrl},defaultHead{'H',Ctrl},recovery{'U',Ctrl|Shift};
inline bool same(Chord a,Chord b){return a.key==b.key&&a.mods==b.mods;}
inline bool modifier(int key){return key==VK_CONTROL||key==VK_LCONTROL||key==VK_RCONTROL||key==VK_MENU||key==VK_LMENU||key==VK_RMENU||key==VK_SHIFT||key==VK_LSHIFT||key==VK_RSHIFT||key==VK_LWIN||key==VK_RWIN;}
inline bool valid(Chord c){
    if(c.key<VK_TAB||c.key>0xFE||modifier(c.key)||c.mods<0||c.mods>7||c.mods==7)return false;
    if(c.key==VK_F7||c.key==VK_ESCAPE||c.key==VK_RETURN||c.key==VK_BACK||c.key==VK_DELETE||c.key==VK_UP||c.key==VK_DOWN||c.key==VK_LEFT||c.key==VK_RIGHT)return false;
    if(same(c,recovery)||(c.key=='K'&&(c.mods&(Ctrl|Alt))==(Ctrl|Alt)))return false;
    return true;
}
inline void describe(Chord c,char* out,size_t n){
    char key[24]{};
    if((c.key>='A'&&c.key<='Z')||(c.key>='0'&&c.key<='9')){key[0]=char(c.key);}
    else if(c.key>=VK_F1&&c.key<=VK_F24)snprintf(key,sizeof key,"F%d",c.key-VK_F1+1);
    else{UINT scan=MapVirtualKeyA(c.key,MAPVK_VK_TO_VSC_EX);LONG param=LONG((scan&0xff)<<16);if(scan&0xff00)param|=1<<24;
        if(!GetKeyNameTextA(param,key,int(sizeof key)))snprintf(key,sizeof key,"VK %d",c.key);}
    snprintf(out,n,"%s%s%s%s",c.mods&Ctrl?"Ctrl+":"",c.mods&Alt?"Alt+":"",c.mods&Shift?"Shift+":"",key);
}
inline void gearText(char* b,size_t n,int mode,bool verified,bool applied,const uditrans::Command& c,int actual){
    if(!verified){snprintf(b,n,"--");return;}
    if(mode==uditrans::Simple){
        if(actual==-1)snprintf(b,n,"R");else if(actual>=1&&actual<=16)snprintf(b,n,"%d",actual);else snprintf(b,n,"--");return;
    }
    if(!applied){snprintf(b,n,"--");return;}
    if(mode==uditrans::Real){
        if((c.selection==uditrans::Forward||c.selection==uditrans::Sport)&&actual>=1&&actual<=16)
            snprintf(b,n,"%s%d",uditrans::selectName(c.selection),actual);
        else if(c.selection==uditrans::Manual&&c.gear>=1&&c.gear<=16)snprintf(b,n,"M%d",c.gear);
        else snprintf(b,n,"%s",uditrans::selectName(c.selection));return;}
    if(mode==uditrans::HPattern){
        if(c.gear>0&&c.gear<=16)snprintf(b,n,"H%d",c.gear);
        else if(c.gear==-1)snprintf(b,n,"R");else snprintf(b,n,"N");
        return;
    }
    snprintf(b,n,"--");
}
inline float revPedal(bool enabled,bool engine,const uditrans::Command& c,unsigned open,float a,float b,float speed,float gas,float brake,float rpm,float redline){
    if(!enabled||!engine||c.selection!=uditrans::Neutral||c.gear!=0||c.rejected||!c.ownClutch||!(c.engagement<=.005f)||!(c.rev>=0)||open!=1||!(std::abs(a)<=.005f&&std::abs(b)<=.005f)||!(speed>=0&&speed<.25f)||!(brake>=.15f)||!(gas>.025f&&gas<=1.f)||!(rpm>250&&redline>1000&&rpm<=redline&&c.rev<=redline))return 0;
    return gas*std::clamp((redline-rpm)/(redline*.06f),0.f,1.f);
}
}
