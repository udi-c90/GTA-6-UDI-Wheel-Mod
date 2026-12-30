#pragma once
// Experimental GTA VI 1.0.2.1 engine steering read override.
// No disk/game executable modification. The ViceHook detour is scoped to
// the current driver's control component and the exact steering property.
#include <atomic>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <intrin.h>
#include "main.h"

namespace exclusive {
constexpr uint64_t key=0x74D5E09100000000ull; // joaat("steering") in high cell
constexpr size_t readerRva=0x4EC2DA0, getterRva=0x54943E0;
constexpr size_t candidateReturn=0x5048018;
constexpr uint32_t build=1794606036u;
constexpr unsigned char readerBytes[]={
    0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xEC,0x28,0x48,0x89,0xD6,
    0x4C,0x89,0xC2,0x4C,0x89,0xC7,0x48,0x89,0xCB,0xE8,0xB6,0x03,0x00,0x00};
constexpr unsigned char getterBytes[]={
    0x56,0x57,0x53,0x48,0x83,0xEC,0x30,0x48,0x89,0xCF,0x8B,0x49,0x1C,
    0x48,0xBE,0x00,0x00,0x00,0x00,0x91,0xE0,0xD5,0x74};
struct Payload {float value;uint32_t tag;};
static_assert(sizeof(Payload)==8);
using Reader=uintptr_t(*)(void*,Payload*,uint64_t);
inline void* original=nullptr;
inline uintptr_t imageBase=0;
inline size_t imageSize=0;
inline int hook=0;
// Script fiber publishes sequentially. Detour workers only read atomics.
inline std::atomic<uint64_t> epoch{0},until{0};
inline std::atomic<uintptr_t> target{0};
inline std::atomic<uint32_t> desiredBits{0};
inline std::atomic<uint64_t> reads{0},overrides{0},candidateReads{0},candidateOverrides{0};
inline std::atomic<uint32_t> lastBeforeBits{0},lastAfterBits{0},lastTag{0},lastCallerRva{0};
inline thread_local bool capturing=false;
inline thread_local uintptr_t captured=0;
inline thread_local unsigned capturedCount=0;
inline thread_local bool ambiguous=false;
inline uint32_t bits(float value){uint32_t b=0;std::memcpy(&b,&value,4);return b;}
inline float fromBits(uint32_t b){float v=0;std::memcpy(&v,&b,4);return v;}
inline void clear(){
    epoch.fetch_add(1,std::memory_order_acq_rel);
    target.store(0,std::memory_order_relaxed);until.store(0,std::memory_order_relaxed);
    epoch.fetch_add(1,std::memory_order_release);
}
inline bool publish(uintptr_t component,float value,uint64_t now,unsigned lease=120){
    if(!hook||!component||!std::isfinite(value)||std::abs(value)>1.f){clear();return false;}
    epoch.fetch_add(1,std::memory_order_acq_rel);
    target.store(component,std::memory_order_relaxed);
    desiredBits.store(bits(value),std::memory_order_relaxed);
    until.store(now+std::clamp(lease,1u,150u),std::memory_order_relaxed);
    epoch.fetch_add(1,std::memory_order_release);
    return true;
}
inline void beginProbe(){captured=0;capturedCount=0;ambiguous=false;capturing=true;}
inline uintptr_t endProbe(){capturing=false;return (!ambiguous&&capturedCount==1)?captured:0;}
__declspec(noinline) inline uintptr_t detour(void* component,Payload* out,uint64_t property){
    const uintptr_t caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    const auto ret=reinterpret_cast<Reader>(original)(component,out,property);
    if(property!=key||!component||!out)return ret;
    const auto address=reinterpret_cast<uintptr_t>(component);
    if(capturing){
        ++capturedCount;
        if(captured&&captured!=address)ambiguous=true;
        captured=address;
        return ret; // never change the plugin's diagnostic probe
    }
    const auto seq=epoch.load(std::memory_order_acquire);
    if((seq&1)!=0||address!=target.load(std::memory_order_relaxed))return ret;
    const auto deadline=until.load(std::memory_order_relaxed);
    const auto val=desiredBits.load(std::memory_order_relaxed);
    if(!deadline||GetTickCount64()>=deadline||epoch.load(std::memory_order_acquire)!=seq)return ret;
    const float command=fromBits(val);
    if(!std::isfinite(command)||std::abs(command)>1.f)return ret;
    const uint32_t callerRva=(caller>=imageBase&&caller-imageBase<imageSize)?static_cast<uint32_t>(caller-imageBase):0;
    reads.fetch_add(1,std::memory_order_relaxed);
    if(callerRva==candidateReturn)candidateReads.fetch_add(1,std::memory_order_relaxed);
    lastBeforeBits.store(bits(out->value),std::memory_order_relaxed);
    lastTag.store(out->tag,std::memory_order_relaxed);
    // Exact 8-byte scalar output initialized by the game's original function.
    // Replace only the returned steering value and scalar tag, not game memory.
    out->value=command;out->tag=0;
    lastAfterBits.store(val,std::memory_order_relaxed);
    lastCallerRva.store(callerRva,std::memory_order_relaxed);
    overrides.fetch_add(1,std::memory_order_relaxed);
    if(callerRva==candidateReturn)candidateOverrides.fetch_add(1,std::memory_order_relaxed);
    return ret;
}
inline bool install(HMODULE self){
    if(getGameVersion()!=build)return false;
    imageBase=reinterpret_cast<uintptr_t>(getGameImage(&imageSize));
    if(!imageBase||imageSize!=0x0B06D000)return false;
    unsigned char a[sizeof(readerBytes)]{},b[sizeof(getterBytes)]{};
    const auto readAddr=reinterpret_cast<void*>(imageBase+readerRva);
    if(!memRead(readAddr,a,sizeof(a))||!memRead(reinterpret_cast<void*>(imageBase+getterRva),b,sizeof(b)))return false;
    if(std::memcmp(a,readerBytes,sizeof(a))||std::memcmp(b,getterBytes,sizeof(b)))return false;
    hook=hookInstall(self,readAddr,reinterpret_cast<void*>(detour),&original,readerBytes,static_cast<int>(sizeof(readerBytes)));
    return hook>0&&original!=nullptr;
}
}
