// Independent audio-only callback. Research attribution: ACDevkit/Kerosene MIT
// src/drivetrain/vehicle_audio.cpp identifies this build's local throttle stores.
// No game assets, Kerosene runtime, exports, or drivetrain code are used.
#define NOMINMAX
#include <windows.h>
#include <atomic>
#include <cstring>
#include <safetyhook.hpp>
#include "RevAudio27.h"

namespace udiAudio27 {
namespace {
constexpr uintptr_t idRead=0x83e8ff,firstStore=0x83e959,secondStore=0x83e966,engineRead=0x83ea0b;
std::atomic<uint64_t> request{0},heartbeat{0};
std::atomic<bool> want{false},running{false},blocked{false};
std::atomic<int> state{Off};
std::atomic<uint64_t> firstHits{0},secondHits{0},changedHits{0};
std::atomic<uint32_t> lastPair{0};
std::atomic<uintptr_t> image{0};

bool matches(uintptr_t address,const char* bytes,size_t size){
    unsigned char observed[32];SIZE_T got=0;
    return size<=sizeof observed&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(address),observed,size,&got)&&got==size&&!memcmp(observed,bytes,size);
}
bool checked(uintptr_t base){
    return base&&matches(base+idRead,"\x8b\xa8\x9c\x00\x00\x00",6)
       &&matches(base+firstStore,"\xe8\x02\x44\x68\x04\x48\x89\xd9\xc5\xfa\x11\x46\x08",13)
       &&matches(base+secondStore,"\xe8\xf5\x43\x68\x04\x48\x89\xd9\xc5\xfa\x11\x46\x0c",13)
       &&matches(base+engineRead,"\xc5\xfa\x10\x44\x11\x34\x48\x8d\x04\x11",10);
}
bool alive(uint64_t limit){
    const auto now=GetTickCount64(),at=heartbeat.load(std::memory_order_acquire);
    return want.load(std::memory_order_acquire)&&at&&now>=at&&now-at<=limit;
}
void sample(SafetyHookContext& regs,bool first){
    if(!want.load(std::memory_order_acquire)||state.load(std::memory_order_acquire)!=Ready)return;
    const auto at=heartbeat.load(std::memory_order_acquire);
    const auto packed=request.load(std::memory_order_acquire);
    if(at!=heartbeat.load(std::memory_order_acquire))return;
    const float wanted=value(packed,uint32_t(regs.rbp),at,GetTickCount64());
    if(wanted<=0.f)return;
    float before=regs.xmm0.f32[0];
    const float after=audioLoad(before,wanted);
    if(!std::isfinite(before)||before<0.f||before>1.f)return;
    (first?firstHits:secondHits).fetch_add(1,std::memory_order_relaxed);
    lastPair.store((uint32_t(std::lround(before*65535.f))<<16)|uint32_t(std::lround(after*65535.f)),std::memory_order_relaxed);
    if(after>before){
        // Only a register used by this local audio snapshot store is modified.
        // Never write a throttle, clutch, ratio, vehicle, or engine component.
        regs.xmm0.f32[0]=after;
        changedHits.fetch_add(1,std::memory_order_relaxed);
    }
}
void onFirst(SafetyHookContext& c){sample(c,true);}
void onSecond(SafetyHookContext& c){sample(c,false);}
void installAndRun(){
    const uintptr_t base=image.load();
    if(!alive(500))return;
    if(!checked(base)){state=Conflict;blocked=true;return;}
    // Hooks are owned by this worker, never installed or removed from DllMain.
    auto first=safetyhook::create_mid(base+firstStore+5,onFirst);
    if(!first){state=Failure;blocked=true;return;}
    // The second store must still be original. A conflict fails closed.
    if(!matches(base+secondStore,"\xe8\xf5\x43\x68\x04\x48\x89\xd9\xc5\xfa\x11\x46\x0c",13)){
        state=Conflict;blocked=true;return;
    }
    auto second=safetyhook::create_mid(base+secondStore+5,onSecond);
    if(!second){state=Failure;blocked=true;return;}
    state.store(Ready,std::memory_order_release);
    while(alive(750))Sleep(25);
    request.store(0,std::memory_order_release);
    state.store(Off,std::memory_order_release);
    // RAII unhooks before the borrowed DLL reference is released.
}
DWORD WINAPI worker(void* module){
    try{installAndRun();}catch(...){state=Failure;blocked=true;}
    request.store(0,std::memory_order_release);
    if(state.load()==Connecting)state=Off;
    running.store(false,std::memory_order_release);
    FreeLibraryAndExitThread(static_cast<HMODULE>(module),0);
    return 0;
}
}
void clear(){request.store(0,std::memory_order_release);}
void stop(){clear();want.store(false,std::memory_order_release);heartbeat.store(0,std::memory_order_release);}
void tick(bool enabled,uintptr_t gameBase,uint32_t owner,float load,uint64_t now){
    if(!enabled||!gameBase){stop();blocked.store(false);if(!running.load())state=Off;return;}
    image.store(gameBase);
    request.store(pack(owner,load),std::memory_order_release);
    heartbeat.store(now,std::memory_order_release);
    want.store(true,std::memory_order_release);
    if(blocked.load()||running.exchange(true))return;
    state=Connecting;
    HMODULE module=nullptr;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,reinterpret_cast<LPCWSTR>(&worker),&module)){
        running=false;state=Failure;blocked=true;return;
    }
    HANDLE thread=CreateThread(nullptr,0,worker,module,0,nullptr);
    if(thread)CloseHandle(thread);
    else{running=false;state=Failure;blocked=true;FreeLibrary(module);}
}
Diagnostics diagnostics(){
    uint32_t pair=lastPair.load(std::memory_order_relaxed);
    return {state.load(),firstHits.load(),secondHits.load(),changedHits.load(),
      float(pair>>16)/65535.f,float(pair&0xffffu)/65535.f};
}
const char* status(){
    switch(state.load()){
    case Connecting:return "Audio: connecting";
    case Ready:return "Audio: ready (neutral only)";
    case Conflict:return "Audio: unavailable / hook conflict";
    case Failure:return "Audio: unavailable / hook failed";
    default:return "Audio: standby";
    }
}
}
