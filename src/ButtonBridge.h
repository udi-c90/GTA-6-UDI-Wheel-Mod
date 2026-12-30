#pragma once
#include "Paths31.h"
#include <windows.h>
#include <cstdint>
#include <cstring>
namespace udibtn {
constexpr const wchar_t* path=udipath31::buttonPacket;
constexpr unsigned maxDevices=16,bitCount=144,words=5;
struct DeviceState{GUID id{};char name[48]{};uint32_t buttons[words]{};};
struct Packet{uint32_t magic=0x39424455,ver=1,pid=0,count=0;uint64_t tick=0,seq=0;DeviceState dev[maxDevices]{};};
struct Slot{Packet p;uint64_t digest;};
inline bool equal(const GUID& a,const GUID& b){return !memcmp(&a,&b,sizeof(GUID));}
inline bool valid(const Packet& p){return p.magic==0x39424455&&p.ver==1&&p.pid&&p.seq&&p.count<=maxDevices;}
inline bool fresh(const Packet& p,uint64_t now,uint32_t pid){return valid(p)&&p.pid==pid&&p.tick<=now&&now-p.tick<=200;}
inline uint64_t hash(const Packet& p){uint64_t h=14695981039346656037ull;auto a=reinterpret_cast<const unsigned char*>(&p);for(size_t i=0;i<sizeof p;++i){h^=a[i];h*=1099511628211ull;}return h;}
inline HANDLE open(bool writer){return CreateFileW(path,writer?GENERIC_WRITE:GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,writer?OPEN_ALWAYS:OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);}
inline bool write(HANDLE h,const Packet& p){Slot s{p,hash(p)};LARGE_INTEGER at{};at.QuadPart=(p.seq&1)*sizeof s;DWORD n=0;return SetFilePointerEx(h,at,nullptr,FILE_BEGIN)&&WriteFile(h,&s,sizeof s,&n,nullptr)&&n==sizeof s;}
inline bool read(HANDLE h,Packet& p){Slot s[2]{};LARGE_INTEGER at{};DWORD n=0;bool ok=false;
    if(!SetFilePointerEx(h,at,nullptr,FILE_BEGIN)||!ReadFile(h,s,sizeof s,&n,nullptr))return false;
    for(unsigned i=0;i<2;++i)if(n>=(i+1)*sizeof(Slot)&&valid(s[i].p)&&s[i].digest==hash(s[i].p)&&(!ok||s[i].p.tick>p.tick||(s[i].p.tick==p.tick&&s[i].p.seq>p.seq))){p=s[i].p;ok=true;}
    return ok;
}
inline const DeviceState* find(const Packet& p,const GUID& id){for(unsigned i=0;i<p.count&&i<maxDevices;i++)if(equal(p.dev[i].id,id))return &p.dev[i];return nullptr;}
inline bool down(const DeviceState& d,unsigned b){return b<bitCount&&(d.buttons[b/32]&(1u<<(b%32)));}
inline void set(DeviceState& d,unsigned b){if(b<bitCount)d.buttons[b/32]|=1u<<(b%32);}
inline bool down(const Packet& p,const GUID& id,unsigned b){auto d=find(p,id);return d&&down(*d,b);}
}
