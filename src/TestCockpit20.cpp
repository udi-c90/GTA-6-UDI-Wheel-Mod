#include "CockpitMath20.h"
#include <cassert>
#include <cstdio>
int main(){
    using namespace cabmath;
    assert(std::abs(vertical(90)-58.7155f)<.01f);
    assert(vertical(50)<vertical(90)&&vertical(120)>vertical(90));
    assert(fov(.9f,false,120)==.9f);
    assert(std::abs(fov(.9f,true,90)-vertical(90)*rad)<.0001f);
    assert(std::abs(fov(60,true,90)-vertical(90))<.001f);
    assert(validFov(fov(.9f,true,50))&&validFov(fov(60,true,120)));
    assert(!validFov(0)&&!validFov(4));
    assert(rotationUnit(1.5f,0,0,-std::sin(1.5f),std::cos(1.5f))==rad);
    assert(rotationUnit(90,0,0,-1,0)==1.f);
    assert(rotationUnit(4,0,0,-std::sin(4.f*rad),std::cos(4.f*rad))==1.f);
    assert(lookTarget(-1)==85&&lookTarget(1)==-85&&lookTarget(2)==180);
    float a=0;for(int i=0;i<60;++i)a=smoothLook(a,85,.016f);assert(std::abs(a-85)<.01f);
    for(int i=0;i<60;++i)a=smoothLook(a,0,.016f);assert(std::abs(a)<.01f);
    printf("Cockpit20 math: all tests passed\n");
}
