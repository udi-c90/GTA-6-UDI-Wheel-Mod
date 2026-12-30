
// Exercise the actual callback logic against private mock gearboxes;
// no game process or memory is modified.
#include "NativeClutch091.cpp"
#include <cassert>
#include <cstdio>
using namespace udiClutch091;
template<typename T> T& field(unsigned char* b,unsigned o){return *reinterpret_cast<T*>(b+o);}
int main(){
    alignas(16) unsigned char v[256]{},b[256]{},other[256]{};
    auto box=reinterpret_cast<uintptr_t>(b);
    field<uint32_t>(v,0x9c)=123;
    field<uintptr_t>(b,0)=reinterpret_cast<uintptr_t>(v);
    field<int>(b,0x50)=2;field<int>(b,0xd4)=7;
    field<float>(b,0x54)=1;field<float>(b,0x58)=1;field<float>(b,0x60)=1;
    auto now=GetTickCount64();
    owner=box;ecsId=123;gearType=2;epoch=7;began=now-80;state=Ready;request=(now<<16);
    SafetyHookContext c{};c.rsi=box;c.rcx=box;
    onPost(c);assert(field<float>(b,0x54)==0&&field<float>(b,0x58)==0&&field<float>(b,0x60)==0&&b[0x6c]==1);
    c.rcx=0x112200;onFlag(c);assert(c.rcx==0x112201);
    c.rcx=box;onSolve(c);
    c.xmm0.f32[0]=200.f;onTorque(c);assert(c.xmm0.f32[0]==0&&corrected.load()==1);
    assert(diagnostics(GetTickCount64()).openConfirmed);
    field<float>(other,0x58)=1;c.rsi=reinterpret_cast<uintptr_t>(other);onPost(c);
    assert(field<float>(other,0x58)==1);
    // The alternate native gearbox type uses a coupling multiplier.
    epoch=8;gearType=4;field<int>(b,0x50)=4;request=(GetTickCount64()<<16);
    c.rsi=box;c.rcx=box;onPost(c);c.xmm0.f32[0]=60;onAltTorque(c);
    assert(c.xmm0.f32[0]==0&&diagnostics(GetTickCount64()).openConfirmed);
    // Type 3 solver's leaf call must match the specific known caller.
    epoch=9;gearType=3;field<int>(b,0x50)=3;request=(GetTickCount64()<<16);
    image=0x140000000ull;uintptr_t ret=image.load()+0x24e5889;c.rsp=reinterpret_cast<uintptr_t>(&ret);
    onPost(c);c.xmm0.f32[0]=40;onAltScale(c);assert(c.xmm0.f32[0]==0&&diagnostics(GetTickCount64()).openConfirmed);
    // Partial bite and release of ownership.
    epoch=10;request=(GetTickCount64()<<16)|quantize(.42f);onPost(c);
    assert(std::abs(field<float>(b,0x58)-.42f)<.001f&&b[0x6c]==1);
    assert(!diagnostics(GetTickCount64()).openConfirmed);
    clear();field<float>(b,0x58)=.73f;onPost(c);assert(field<float>(b,0x58)==.73f);
    state=Off;std::puts("Native clutch callback mock: isolation, type 2/3/4, partial bite, zero torque and release PASS");
}
