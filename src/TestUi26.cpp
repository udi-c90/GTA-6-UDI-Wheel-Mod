#define NOMINMAX
#include "Ui26.h"
#include <cassert>
#include <iostream>
int main(){
    using namespace udi26;
    using namespace uditrans;
    assert(valid(defaultMenu)&&valid(defaultHead)&&!valid(recovery));
    assert(!valid({'K',Ctrl|Alt})&&!valid({VK_F7,0})&&!valid({VK_CONTROL,0})&&!valid({'A',7}));
    assert(valid({'M',Ctrl|Shift})&&valid({VK_F12,0})&&same(defaultMenu,{'U',Ctrl})&&!same(defaultMenu,{'U',0}));
    char b[48];describe(defaultMenu,b,sizeof b);assert(!strcmp(b,"Ctrl+U"));describe(defaultHead,b,sizeof b);assert(!strcmp(b,"Ctrl+H"));
    Command c{}; c.gear=3;c.selection=Manual;gearText(b,sizeof b,HPattern,true,true,c,2);assert(!strcmp(b,"H3"));
    c.gear=-1;gearText(b,sizeof b,HPattern,true,true,c,-1);assert(!strcmp(b,"R"));
    c.gear=0;c.selection=Neutral;gearText(b,sizeof b,HPattern,true,true,c,1);assert(!strcmp(b,"N"));
    for(int sel: {Neutral,Forward,Reverse,Sport,Parking}){c.selection=sel;gearText(b,sizeof b,Real,true,true,c,3);assert(!strcmp(b,sel==Forward?"D3":sel==Sport?"S3":selectName(sel)));}
    gearText(b,sizeof b,Simple,true,true,c,4);assert(!strcmp(b,"4"));gearText(b,sizeof b,Simple,true,true,c,-1);assert(!strcmp(b,"R"));
    gearText(b,sizeof b,Simple,false,true,c,7);assert(!strcmp(b,"--"));
    gearText(b,sizeof b,HPattern,true,false,c,7);assert(!strcmp(b,"--"));
    c={};c.ownClutch=true;c.rev=3100;
    auto pedal=[&](bool enable=true,bool engine=true,unsigned open=1,float a=0,float clutchB=0,float speed=0,float gas=.5f,float brake=.3f,float rpm=3100,float redline=6500){return revPedal(enable,engine,c,open,a,clutchB,speed,gas,brake,rpm,redline);};
    assert(pedal()==.5f&&pedal(false)==0&&pedal(true,false)==0&&pedal(true,true,0)==0&&pedal(true,true,1,.1f)==0&&pedal(true,true,1,0,.1f)==0);
    assert(pedal(true,true,1,0,0,.3f)==0&&pedal(true,true,1,0,0,0,.5f,0)==0);
    assert(pedal(true,true,1,0,0,0,.5f,.3f,6500)==0);
    c.selection=Parking;assert(pedal()==0);c.selection=Forward;assert(pedal()==0);
    c.selection=Neutral;c.gear=1;assert(pedal()==0);c.gear=0;c.rejected=true;assert(pedal()==0);
    c.rejected=false;c.engagement=.2f;assert(pedal()==0);c.engagement=0;c.rev=-1;assert(pedal()==0);
    std::cout<<"Alpha26 UI shortcut, gear labels and stationary rev interlocks PASS\n";
}
