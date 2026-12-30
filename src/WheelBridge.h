// File-backed bridge: original UDI reader packet + integrity-checked alternating slots.
#pragma once
#include "Paths31.h"
#include "udi_raw_protocol.h"
namespace bridge {
inline constexpr const wchar_t* path=udipath31::wheelPacket;
struct Slot { udiraw::Packet packet; uint64_t sampleTag; uint64_t checksum; };
static_assert(sizeof(Slot)==72);
inline uint64_t digest(const udiraw::Packet& p) {
    auto* bytes=reinterpret_cast<const unsigned char*>(&p);
    uint64_t h=14695981039346656037ull;
    for(size_t i=0;i<sizeof(p);++i){h^=bytes[i];h*=1099511628211ull;}
    return h;
}
inline bool intact(const Slot& s){
    return udiraw::compatible(s.packet)&&s.packet.sample&&s.sampleTag==(s.packet.sample^0x2A4E745A8ABF019Bull)&&s.checksum==digest(s.packet);
}
inline bool write(HANDLE h,const udiraw::Packet& p){
    Slot s{p,p.sample^0x2A4E745A8ABF019Bull,digest(p)};
    LARGE_INTEGER at{};at.QuadPart=(p.sample&1)*sizeof(Slot);
    DWORD count=0;
    return SetFilePointerEx(h,at,nullptr,FILE_BEGIN)&&WriteFile(h,&s,sizeof(s),&count,nullptr)&&count==sizeof(s);
}
inline bool read(HANDLE h,udiraw::Packet& p){
    Slot slots[2]{};LARGE_INTEGER at{};DWORD count=0;
    if(!SetFilePointerEx(h,at,nullptr,FILE_BEGIN)||!ReadFile(h,slots,sizeof(slots),&count,nullptr))return false;
    bool found=false;
    for(int i=0;i<2;++i){
        if(count<(i+1)*sizeof(Slot)||!intact(slots[i]))continue;
        const auto& q=slots[i].packet;
        if(!found||q.tickMs>p.tickMs||(q.tickMs==p.tickMs&&q.sample>p.sample)){p=q;found=true;}
    }
    return found;
}
inline HANDLE openReader(){
    return CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
}
}
