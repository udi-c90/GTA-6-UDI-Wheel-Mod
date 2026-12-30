#include "StockLookMath24.h"
#include <cassert>
#include <cstdio>
int main(){
    using namespace stockhead24;
    AngleScale a,b,c;
    assert(std::abs(a.read(.5f,28.65f)-28.65f)<.1f&&a.known);
    assert(std::abs(b.read(30,30)-30)<.01f);
    assert(std::abs(c.read(-.5f,28.65f)-28.65f)<.1f&&c.flipped);
    Axis yaw; assert(yaw.step(40,0)<0);assert(yaw.step(-40,0)>0);assert(yaw.step(0,0)==0);
    Axis sim;float pos=0;for(int i=0;i<240;i++){const float cmd=sim.step(30,pos);pos-=cmd*3.f;}
    assert(std::abs(pos-30)<1.f);for(int i=0;i<240;i++)pos-=sim.step(0,pos)*3.f;
    assert(std::abs(pos)<1.f);
    Axis invert;pos=0;for(int i=0;i<240;i++)pos+=invert.step(35,pos)*3.f;
    assert(invert.adjusted&&std::abs(pos-35)<1.f);
    invert.idle();assert(!invert.seen&&invert.previousCommand==0);
    std::puts("Native stock look: units, direction, clamp, convergence, reverse polarity, release PASS");
}
