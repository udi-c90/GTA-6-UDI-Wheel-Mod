#define NOMINMAX
#include "udi_raw_protocol.h"
#include <cassert>
#include <cstdio>
int main(){
 HANDLE h=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(udiraw::Shared),nullptr);assert(h);
 auto* wr=static_cast<udiraw::Shared*>(MapViewOfFile(h,FILE_MAP_WRITE,0,0,sizeof(udiraw::Shared)));
 auto* rd=static_cast<const udiraw::Shared*>(MapViewOfFile(h,FILE_MAP_READ,0,0,sizeof(udiraw::Shared)));assert(wr&&rd);
 ZeroMemory(wr,sizeof(*wr));udiraw::Packet p{};p.writerPid=123;p.tickMs=1000;p.sample=1;p.flags=3;p.wheel=32768;p.gas=12345;p.brake=65535;p.clutch=65535;
 udiraw::publish(wr,p);udiraw::Packet q{};assert(udiraw::snapshot(rd,q)&&udiraw::ready(q,1000)&&q.gas==12345);
 assert(!udiraw::ready(q,999)&&!udiraw::ready(q,1201));InterlockedIncrement(&wr->sequence);assert(!udiraw::snapshot(rd,q));InterlockedIncrement(&wr->sequence);
 p.tickMs=1016;p.sample=2;p.gas=456;udiraw::publish(wr,p);assert(udiraw::snapshot(rd,q)&&q.sample==2&&q.gas==456);
 UnmapViewOfFile(rd);UnmapViewOfFile(wr);CloseHandle(h);puts("Alpha30: shared raw input publication, read-only view, sequence and watchdog PASS");
}
