#include "MouseLook23.h"
#include "MouseBridge23.h"
#include <cassert>
#include <cstdio>
int main(int argc,char**){
    using namespace udimouse;
    if(argc>1){
        Reader r;
        wchar_t exe[MAX_PATH];GetFullPathNameW(L"UDI_CameraMouse23.exe",MAX_PATH,exe,nullptr);
        bool ready=false;
        for(int i=0;i<150;++i){r.poll(true,false,GetTickCount64(),exe,GetCurrentProcessId());if(r.state==2){ready=true;break;}Sleep(20);}
        printf("CameraMouse23 IPC probe: heartbeat=%llu, state=%d, capture disabled; no mouse movement collected\n",(unsigned long long)r.lastHeartbeat,r.state);
        r.close();return ready?0:3;
    }
    Look l;l.step(true,true,100,.016f,100,50,1,3);assert(std::abs(l.yaw+12)<.001f&&std::abs(l.pitch+6)<.001f);
    l.step(true,true,3099,.016f,0,0,1,3);assert(!l.returning&&std::abs(l.yaw+12)<.001f);
    for(int i=0;i<100;++i)l.step(true,true,3100+i*16,.016f,0,0,1,3);
    assert(std::abs(l.yaw)<.03f&&std::abs(l.pitch)<.03f);
    l.step(true,false,5000,.016f,-100,-50,1,3);float y=l.yaw;
    l.step(true,false,20000,.05f,0,0,1,3);assert(l.yaw==y&&!l.returning);
    l.step(true,false,20010,.016f,0,50,1,3,true);assert(l.pitch>0);
    l.step(false,false,20100,.016f,0,0,1,3);assert(l.yaw==0&&l.pitch==0);
    Packet p{},q{};p.gamePid=123;p.writerPid=456;p.totalX=321;p.totalY=-123;p.sequence=2;
    assert(snapshot(&p,q)&&q.totalX==321&&q.totalY==-123);p.sequence=3;assert(!snapshot(&p,q));
    printf("MouseLook23: raw packet layout, signed look, delayed return, no-return without head tracking, inversion, disable and seqlock passed\n");
}
