#pragma once
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include <windows.h>
#include <dinput.h>
#include <cstdint>
#include "Paths31.h"
namespace ffbgate33 {
constexpr DWORD unsafe=DIGFFS_PAUSED|DIGFFS_POWEROFF|DIGFFS_SAFETYSWITCHOFF|DIGFFS_DEVICELOST|DIGFFS_ACTUATORSOFF;
inline bool contradictory(DWORD flags,HRESULT state,HRESULT gainResult,DWORD gain){return SUCCEEDED(state)&&SUCCEEDED(gainResult)&&gain>0&&(flags&DIGFFS_USERFFSWITCHOFF)&&(flags&DIGFFS_ACTUATORSON)&&!(flags&unsafe);}
struct Notice {uint32_t tag=0x33474646,bytes=sizeof(Notice),game=0,reader=0;uint64_t tick=0;GUID wheel{};DWORD flags=0,gain=0;uint64_t hash=0;};
inline uint64_t digest(Notice n){n.hash=0;uint64_t h=14695981039346656037ull;const auto* p=reinterpret_cast<const unsigned char*>(&n);for(size_t i=0;i<sizeof(n);++i){h^=p[i];h*=1099511628211ull;}return h;}
inline bool path(wchar_t (&f)[1200]){return swprintf_s(f,L"%lsffb_gate_alpha33.bin",udipath31::root)>=0;}
inline bool publish(Notice n){wchar_t f[1200]{};if(!path(f))return false;n.hash=digest(n);HANDLE h=CreateFileW(f,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(h==INVALID_HANDLE_VALUE)return false;DWORD bytes=0;bool ok=WriteFile(h,&n,sizeof n,&bytes,nullptr)&&bytes==sizeof n;CloseHandle(h);return ok;}
inline bool current(Notice n,uint64_t now,DWORD game,DWORD reader,const GUID& wheel){return n.tag==0x33474646&&n.bytes==sizeof n&&n.hash==digest(n)&&n.game==game&&n.reader==reader&&reader&&n.tick<=now&&now-n.tick<=1500&&IsEqualGUID(n.wheel,wheel)&&contradictory(n.flags,S_OK,S_OK,n.gain);}
inline bool read(Notice& out,uint64_t now,DWORD game,DWORD reader,const GUID& wheel){wchar_t f[1200]{};if(!path(f))return false;HANDLE h=CreateFileW(f,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);if(h==INVALID_HANDLE_VALUE)return false;Notice n{};DWORD b=0;bool ok=ReadFile(h,&n,sizeof n,&b,nullptr)&&b==sizeof n;CloseHandle(h);if(!ok||!current(n,now,game,reader,wheel))return false;out=n;return true;}
}
