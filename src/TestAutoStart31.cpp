#include "AutoStart31.h"
#include <cassert>
#include <cstdio>
int main(){
 udi31::StartInput x{true,true,true,true,true,true,true,true,true,false,true,false,false,0,0,true,1000};
 assert(udi31::shouldStart(x));x.setting=false;assert(!udi31::shouldStart(x));x.setting=true;x.acceleratorEdge=false;assert(!udi31::shouldStart(x));x.acceleratorEdge=true;x.neutral=false;assert(!udi31::shouldStart(x));x.clutch=true;assert(udi31::shouldStart(x));x.speed=2;assert(!udi31::shouldStart(x));x.speed=0;x.rpmValid=false;assert(!udi31::shouldStart(x));x.rpmValid=true;x.engineOff=false;x.rpm=850;assert(!udi31::shouldStart(x));x.rpm=0;x.menu=true;assert(!udi31::shouldStart(x));x.menu=false;x.sinceEngineAction=200;assert(!udi31::shouldStart(x));puts("Alpha31 automatic engine start interlocks PASS");
}
