// UDI Native Wheel raw hardware protocol, v1. Session-local and read-only for the game.
// No virtual HID device, XInput, keyboard emulation or network.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <type_traits>
namespace udiraw {
inline constexpr wchar_t mappingName[]=L"Local\\UDI.NativeWheel.RawInput.v1";
inline constexpr wchar_t mutexName[]=L"Local\\UDI.NativeWheel.RawInput.Writer.v1";
inline constexpr uint32_t magic=0x31574455u; // UDW1
inline constexpr uint32_t version=1;
inline constexpr uint32_t wheelReady=1,shifterReady=2;
inline constexpr uint64_t maxAgeMs=200;
struct Packet {
    uint32_t signature=magic, protocol=version, bytes=sizeof(Packet), writerPid=0;
    uint64_t tickMs=0, sample=0;
    uint32_t flags=0, gearMask=0; // bits 0..6: gears 1..7; bit 7: reverse
    int32_t wheel=0, gas=0, brake=0, clutch=0;
};
struct alignas(8) Shared {
    volatile LONG sequence;
    uint32_t reserved;
    Packet packet;
};
static_assert(sizeof(Packet)==56 && sizeof(Shared)==64,"Protocol ABI");
static_assert(std::is_trivially_copyable_v<Packet> && sizeof(LONG)==4);
inline void publish(Shared* s,const Packet& p){
    // Single writer holds the named mutex. An odd sequence means an incomplete update.
    InterlockedIncrement(&s->sequence);
    MemoryBarrier();
    std::memcpy(&s->packet,&p,sizeof(p));
    MemoryBarrier();
    InterlockedIncrement(&s->sequence);
}
inline bool snapshot(const Shared* s,Packet& p){
    if(!s)return false;
    for(int tries=0;tries<4;tries++){
        LONG first=s->sequence;if(first&1)continue;
        MemoryBarrier();
        Packet copy;std::memcpy(&copy,&s->packet,sizeof(copy));
        MemoryBarrier();
        LONG second=s->sequence;
        if(first==second&&!(second&1)){p=copy;return true;}
    }
    return false;
}
inline bool compatible(const Packet& p){
    return p.signature==magic&&p.protocol==version&&p.bytes==sizeof(Packet)&&p.writerPid!=0;
}
inline bool ready(const Packet& p,uint64_t now){
    if(!compatible(p)||p.flags!=(wheelReady|shifterReady)||!p.sample||!p.tickMs||
       p.tickMs>now||now-p.tickMs>maxAgeMs||p.gearMask>255)return false;
    auto axis=[](int32_t v){return v>=0&&v<=65535;};
    return axis(p.wheel)&&axis(p.gas)&&axis(p.brake)&&axis(p.clutch);
}
inline int gear(uint32_t mask){
    if(mask==0)return 0;
    if(mask>255||(mask&(mask-1)))return 99; // ambiguous slots: never guess
    int i=0;while(!(mask&1)){mask>>=1;++i;}
    return i==7?-1:i+1;
}
}
