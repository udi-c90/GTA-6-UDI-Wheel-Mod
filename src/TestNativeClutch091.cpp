
#include "NativeClutch091.h"
#include "TransmissionLogic.h"
#include <cassert>
#include <cstdio>
using namespace udiClutch091;
int main(){
    assert(!supportedType(0)&&supportedType(1)&&supportedType(4)&&!supportedType(5));
    assert(normalized(0.004f)==0.f&&normalized(.999f)==1.f&&slipping(.05f)&&slipping(.5f)&&!slipping(1.f));
    assert(decode(quantize(.5f))>.499f&&decode(quantize(.5f))<.501f);
    const uint64_t now=1000,start=850,valid=stamp(10,980),wrong=stamp(11,980),stale=stamp(10,800);
    assert(confirmedOpen(true,true,10,now,start,valid,valid,valid));
    assert(!confirmedOpen(true,true,10,now,start,valid,valid,0));
    assert(!confirmedOpen(true,true,10,now,start,valid,stale,valid));
    assert(!confirmedOpen(true,true,10,now,start,valid,valid,wrong));
    assert(!confirmedOpen(true,false,10,now,start,valid,valid,valid));
    assert(!confirmedOpen(true,true,10,now,990,valid,valid,valid));
    assert(freeRev(true,true,false,false,true,false,.8f));
    assert(freeRev(true,false,true,false,true,false,.8f));
    assert(!freeRev(false,true,false,false,true,false,.8f));
    assert(!freeRev(true,true,false,true,true,false,.8f));
    assert(!freeRev(true,true,false,false,false,false,.8f));
    assert(!freeRev(true,true,false,false,true,true,.8f));
    assert(!freeRev(true,false,false,false,true,false,.8f));
    assert(uditrans::clutchEngagement(0,.55f,.70f,1)==1.f);
    assert(uditrans::clutchEngagement(.55f,.55f,.70f,1)>.49f);
    assert(uditrans::clutchEngagement(1,.55f,.70f,1)==0.f);
    std::puts("Native clutch proof, slip curve and free-rev policy: PASS");
}
