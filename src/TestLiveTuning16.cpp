#include "LiveTuning16.h"
#include <cassert>
#include <cstdio>
int main(){
 const uint32_t menu=2048,phone=1024,pause=16;
 using udiui::drivingAllowed;
 assert(drivingAllowed(0,menu,0,0,false));
 assert(drivingAllowed(menu,menu,42,42,true));
 assert(drivingAllowed(0,menu,42,42,true)); // menu opened after cached game-state read
 assert(drivingAllowed(menu,menu,0,0,false)); // menu closed after cached game-state read
 assert(!drivingAllowed(menu,menu,41,42,true));
 assert(!drivingAllowed(menu,menu,41,0,false));
 assert(!drivingAllowed(menu|phone,menu,42,42,true));
 assert(!drivingAllowed(pause,menu,0,0,false));
 puts("PASS live tuning: own menu and frame-cache transitions keep control; foreign menus, phone and pause reject.");
}
