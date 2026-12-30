#include <cassert>
#include <cstdio>
#include "ExclusiveSteering.h"

static uintptr_t fake(void*,exclusive::Payload* out,uint64_t){
    if(out){out->value=.42f;out->tag=7;}
    return 0x1234;
}
int main(){
    using namespace exclusive;
    int a=1,b=2;Payload p{};
    original=reinterpret_cast<void*>(fake);hook=1;
    auto read=[&](void* who,uint64_t prop){return detour(who,&p,prop);};
    clear();
    assert(read(&a,key)==0x1234&&p.value==.42f&&p.tag==7);
    assert(publish(reinterpret_cast<uintptr_t>(&a),-.25f,GetTickCount64()));
    assert(read(&a,key)==0x1234&&p.value==-.25f&&p.tag==0);
    assert(read(&b,key)==0x1234&&p.value==.42f&&p.tag==7);
    assert(read(&a,key+1)==0x1234&&p.value==.42f&&p.tag==7);
    beginProbe();read(&a,key);assert(endProbe()==reinterpret_cast<uintptr_t>(&a)&&p.value==.42f&&p.tag==7);
    beginProbe();read(&a,key);read(&b,key);assert(endProbe()==0);
    assert(publish(reinterpret_cast<uintptr_t>(&a),1.f,GetTickCount64()));
    assert(read(&a,key)==0x1234&&p.value==1.f&&p.tag==0);
    assert(publish(reinterpret_cast<uintptr_t>(&a),-1.f,GetTickCount64()));
    assert(read(&a,key)==0x1234&&p.value==-1.f&&p.tag==0);
    Sleep(150);assert(read(&a,key)==0x1234&&p.value==.42f&&p.tag==7);
    assert(publish(reinterpret_cast<uintptr_t>(&a),0.f,GetTickCount64()));
    assert(read(&a,key)==0x1234&&p.value==0.f&&p.tag==0);
    clear();assert(read(&a,key)==0x1234&&p.value==.42f&&p.tag==7);
    assert(!publish(reinterpret_cast<uintptr_t>(&a),2.f,GetTickCount64()));
    assert(read(&a,key)==0x1234&&p.value==.42f&&p.tag==7);
    printf("PASS: exact steering property and component match, return preservation, probe isolation, limits, timeout and OFF.\n");
    printf("Offline fake-reader test; actual GTA VI hook still requires live validation.\n");
}
