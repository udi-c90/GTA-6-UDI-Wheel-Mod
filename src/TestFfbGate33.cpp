#include "FfbGate33.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main(){
    using namespace ffbgate33;
    const DWORD f=DIGFFS_USERFFSWITCHOFF|DIGFFS_ACTUATORSON;
    assert(contradictory(f,S_OK,S_OK,10000));
    const DWORD unsafeStates[]={DIGFFS_PAUSED,DIGFFS_POWEROFF,DIGFFS_SAFETYSWITCHOFF,DIGFFS_DEVICELOST,DIGFFS_ACTUATORSOFF}; for(DWORD bad:unsafeStates)assert(!contradictory(f|bad,S_OK,S_OK,10000));
    assert(!contradictory(DIGFFS_USERFFSWITCHOFF,S_OK,S_OK,10000));
    assert(!contradictory(f,S_OK,S_OK,0));
    assert(!contradictory(f,E_FAIL,S_OK,10000));
    assert(!contradictory(f,S_OK,E_FAIL,10000));
    Notice n{};n.game=2;n.reader=3;n.tick=100;n.wheel.Data1=42;n.flags=f;n.gain=10000;n.hash=digest(n);
    assert(current(n,101,2,3,n.wheel));
    GUID other{};assert(!current(n,101,2,3,other));assert(!current(n,101,3,3,n.wheel));assert(!current(n,101,2,4,n.wheel));assert(!current(n,1601,2,3,n.wheel));assert(!current(n,99,2,3,n.wheel));n.gain=1;assert(!current(n,101,2,3,n.wheel));
    puts("FFB33: conflicting status, safety, identity and freshness tests passed");
}

