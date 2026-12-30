#define NOMINMAX
#include <windows.h>
#include "Paths31.h"
#include "WheelBridge.h"
#include "InGameSetup32.h"
#include <cstdio>
int main(){udisetup32::Wizard w;if(!w.begin()){puts("Could not begin");return 2;}w.tick(GetTickCount64());printf("step=%d devices=%zu axes=%zu ready=%d\n",w.step,w.units.size(),w.axes.size(),w.ready);for(size_t i=0;i<w.units.size();++i)printf("device %zu: %s opened=%d\n",i,w.units[i].name,!!w.units[i].dev);w.cancel();return 0;}
