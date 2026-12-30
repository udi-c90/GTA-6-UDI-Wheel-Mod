#include "CameraMath22.h"
#include <cassert>
#include <cstdio>
int main(){
    using namespace cam22;
    P anchor{-.436f,-.210f,.813f};
    P q=seat(anchor,-.06f,.11f,{0,0,0});
    assert(std::abs(q.x+.436f)<.00001f&&std::abs(q.y+.1f)<.00001f&&std::abs(q.z-.753f)<.00001f);
    P t=seat(anchor,-.06f,.11f,{.02f,.03f,.04f});
    assert(std::abs(t.x-q.x-.02f)<.00001f&&std::abs(t.y-q.y-.04f)<.00001f&&std::abs(t.z-q.z-.03f)<.00001f);
    P bx{0,.1f,0},by{-.1f,0,0},bz{0,0,.1f};
    assert(basisValid(bx,by,bz));P off=toBone({-.04f,.02f,.06f},bx,by,bz);
    assert(std::abs(off.x-.02f)<.00001f&&std::abs(off.y-.04f)<.00001f&&std::abs(off.z-.06f)<.00001f);
    assert(!basisValid(bx,bx,bz));assert(!basisValid({0,0,0},by,bz));
    assert(error({1,2,3},{2,2,3},{1,2,3})==0);
    ViewLatch l;assert(l.want(true,false));l.f7(true);assert(!l.want(true,true));l.f7(false);assert(l.want(true,false));l.newContext();assert(!l.want(false,false)&&l.want(false,true));
    printf("Camera22: fixed profile/seat offsets, six-axis composition, attachment basis, pose validation and F7 selection passed\n");
}
