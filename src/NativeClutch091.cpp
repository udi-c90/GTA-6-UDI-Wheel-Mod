// UDI v0.9.1 clutch revision: native clutch capacity, not handling or FFB.
// Hooks are limited to the validated local game build and current gearbox.
#define NOMINMAX
#include <windows.h>
#include <atomic>
#include <bit>
#include <cstring>
#include <safetyhook.hpp>
#include "NativeClutch091.h"
namespace udiClutch091 {
namespace {
constexpr uintptr_t postRva=0x519c5b5,flagRva=0x519c6e9,solveRva=0x5199a00,
                    torqueRva=0x5199a76,resetRva=0x519ada5,altScaleRva=0x5199ba1,altTorqueRva=0x519bfbf;
std::atomic<int> state{Off},gearType{-1};
std::atomic<bool> wanted{false},running{false},blocked{false};
std::atomic<uintptr_t> image{0},owner{0};
std::atomic<uint32_t> ecsId{0},epoch{1};
std::atomic<uint64_t> request{0},began{0},postProof{0},solveProof{0},zeroProof{0};
std::atomic<uint64_t> postHits{0},flagHits{0},solveHits{0},torqueHits{0},zeroHits{0},resetHits{0},corrected{0};
std::atomic<uint32_t> lastPre{std::bit_cast<uint32_t>(-1.f)},lastApplied{std::bit_cast<uint32_t>(-1.f)},lastTorque{0};
// Longer than the 150 ms input lease. The request ceases on explicit release,
// identity change, or watchdog expiry; it cannot spill onto other vehicles.
constexpr uint64_t maxAge=220;
struct Request {uintptr_t box;uint32_t ecs,generation;int type;float engagement;uint64_t tick;};
bool signature(uintptr_t where,const char* expected,size_t n){
    unsigned char got[32]{};SIZE_T count=0;
    return n<=sizeof got&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(where),got,n,&count)&&count==n&&!memcmp(got,expected,n);
}
bool validSites(uintptr_t base){
    return base&&
        signature(base+postRva,"\xc5\xf8\x28\xcf\xc5\x78\x29\xc2\xc5\xf8\x28\xde",12)&&
        signature(base+flagRva,"\x88\x4e\x6c\x48\x83\xc4\x40\x5e\xc3",9)&&
        signature(base+solveRva,"\x80\x79\x6c\x01\x48\x8b\x9c\x24\xf0\x00\x00\x00",12)&&
        signature(base+torqueRva,"\xc4\xc1\x7a\x11\x06\xe8\xf0\x00\x00\x00",10)&&
        signature(base+resetRva,"\x8b\x86\xc4\x00\x00\x00\x48\x8b\x4e\x28\xc5\xfa\x10\x46\x78",15)&&
        signature(base+0x519c5b0,"\xe8\x7b\x0f\x00\x00",5)&&
        signature(base+0x519d8b9,"\xc5\xfa\x11\x46\x58",5)&&
        signature(base+altScaleRva,"\xc5\xfa\x59\x41\x58\xc3",6)&&
        signature(base+altTorqueRva,"\xc5\xfa\x59\x41\x58\xc5\xfa\x5e\xc1",9);
}
bool readRequest(uintptr_t box,Request& r){
    if(state.load(std::memory_order_acquire)!=Ready||!box||box!=owner.load(std::memory_order_acquire))return false;
    const auto gen=epoch.load(std::memory_order_acquire);
    const auto raw=request.load(std::memory_order_acquire);
    const auto id=ecsId.load(std::memory_order_acquire);
    const auto type=gearType.load(std::memory_order_acquire);
    const auto now=GetTickCount64(),at=raw>>16;
    if(!raw||!id||!supportedType(type)||!recent(now,at,maxAge)||gen!=epoch.load(std::memory_order_acquire)||
       box!=owner.load(std::memory_order_acquire))return false;
    r={box,id,gen,type,decode(uint16_t(raw)),now};
    return true;
}
bool validIdentity(const Request& r){
    // The native gearbox stores its owning vehicle at +0; that vehicle's ECS
    // id was independently verified by TransmissionBackend::probe.
    __try{
        auto b=reinterpret_cast<const unsigned char*>(r.box);
        auto v=*reinterpret_cast<const uintptr_t*>(b);
        return v>=0x10000&&*reinterpret_cast<const uint32_t*>(v+0x9c)==r.ecs&&
           *reinterpret_cast<const int*>(b+0x50)==r.type&&
           *reinterpret_cast<const int*>(b+0xd4)>=2&&*reinterpret_cast<const int*>(b+0xd4)<=16;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool apply(const Request& r,float& before){
    if(!validIdentity(r)||epoch.load(std::memory_order_acquire)!=r.generation||
       owner.load(std::memory_order_acquire)!=r.box)return false;
    __try{
        auto b=reinterpret_cast<unsigned char*>(r.box);
        auto a=reinterpret_cast<float*>(b+0x58);
        before=*a;
        if(!std::isfinite(before)||before<-.01f||before>1.01f)return false;
        // +54 = native progressive coupling state, +58 = applied capacity,
        // +60 = target capacity. Slip selection is required at partial bite.
        *reinterpret_cast<float*>(b+0x54)=r.engagement;
        *a=r.engagement;
        *reinterpret_cast<float*>(b+0x60)=r.engagement;
        b[0x6c]=slipping(r.engagement)?1:0;
        return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool update(uintptr_t box,Request& r){
    float before=0;
    if(!readRequest(box,r)||!apply(r,before))return false;
    lastPre.store(std::bit_cast<uint32_t>(before),std::memory_order_relaxed);
    lastApplied.store(std::bit_cast<uint32_t>(r.engagement),std::memory_order_relaxed);
    return true;
}
void onPost(SafetyHookContext& c){
    Request r{};if(!update(c.rsi,r))return;
    postHits.fetch_add(1,std::memory_order_relaxed);postProof.store(stamp(r.generation,r.tick),std::memory_order_release);
}
void onFlag(SafetyHookContext& c){
    Request r{};if(!update(c.rsi,r))return;
    // The following native instruction writes CL to the clutch slip flag.
    c.rcx=(c.rcx&~uintptr_t(0xff))|uintptr_t(slipping(r.engagement)?1:0);
    flagHits.fetch_add(1,std::memory_order_relaxed);
}
void onSolve(SafetyHookContext& c){
    Request r{};if(!update(c.rcx,r))return;
    solveHits.fetch_add(1,std::memory_order_relaxed);solveProof.store(stamp(r.generation,r.tick),std::memory_order_release);
}
void onTorque(SafetyHookContext& c){
    // This executes on the native slip branch, immediately before the final
    // clutch torque output store. RSI holds the verified gearbox on this branch.
    Request r{};if(!readRequest(c.rsi,r)||!validIdentity(r))return;
    float torque=c.xmm0.f32[0];
    if(!std::isfinite(torque))return;
    torqueHits.fetch_add(1,std::memory_order_relaxed);
    lastTorque.store(std::bit_cast<uint32_t>(torque),std::memory_order_relaxed);
    if(r.engagement==0.f){
        if(torque!=0.f){c.xmm0.f32[0]=0.f;corrected.fetch_add(1,std::memory_order_relaxed);}
        zeroHits.fetch_add(1,std::memory_order_relaxed);zeroProof.store(stamp(r.generation,r.tick),std::memory_order_release);
    }
}
bool solverCaller(uintptr_t stack){
    __try{
        auto pc=*reinterpret_cast<const uintptr_t*>(stack),base=image.load();
        if(pc<base)return false;
        auto rva=pc-base;
        return rva==0x24e5889||rva==0x519bfd9||rva==0x51996c7;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
void scaledTorque(SafetyHookContext& c,bool solversOnly){
    // Native types 3 and 4 use a scalar clutch coupling multiplier, not the
    // type 1/2 slip branch. Confirm only the verified calls from their solvers.
    if(solversOnly&&!solverCaller(c.rsp))return;
    Request r{};if(!update(c.rcx,r)||r.type<3||(!solversOnly&&r.type!=4))return;
    const float input=c.xmm0.f32[0];
    if(!std::isfinite(input))return;
    const float torque=input*r.engagement;
    if(!std::isfinite(torque))return;
    lastTorque.store(std::bit_cast<uint32_t>(torque),std::memory_order_relaxed);
    solveHits.fetch_add(1,std::memory_order_relaxed);torqueHits.fetch_add(1,std::memory_order_relaxed);
    solveProof.store(stamp(r.generation,r.tick),std::memory_order_release);
    if(r.engagement==0.f){
        // The next instruction multiplies by +58; zero the multiplicand too.
        // Leave the engine's own base torque and all other outputs untouched.
        c.xmm0.f32[0]=0.f;
        zeroHits.fetch_add(1,std::memory_order_relaxed);zeroProof.store(stamp(r.generation,r.tick),std::memory_order_release);
    }
}
void onAltScale(SafetyHookContext& c){scaledTorque(c,true);}
void onAltTorque(SafetyHookContext& c){scaledTorque(c,false);}
void onReset(SafetyHookContext& c){
    Request r{};if(update(c.rsi,r))resetHits.fetch_add(1,std::memory_order_relaxed);
}
void run(){
    const auto base=image.load();
    if(!wanted.load()||!validSites(base)){state=Conflict;blocked=true;return;}
    auto h1=safetyhook::create_mid(base+postRva,onPost);
    if(!h1){state=Failure;blocked=true;return;}
    auto h2=safetyhook::create_mid(base+flagRva,onFlag);
    if(!h2){state=Failure;blocked=true;return;}
    auto h3=safetyhook::create_mid(base+solveRva,onSolve);
    if(!h3){state=Failure;blocked=true;return;}
    auto h4=safetyhook::create_mid(base+torqueRva,onTorque);
    if(!h4){state=Failure;blocked=true;return;}
    auto h5=safetyhook::create_mid(base+resetRva,onReset);
    if(!h5){state=Failure;blocked=true;return;}
    auto h6=safetyhook::create_mid(base+altScaleRva,onAltScale);
    if(!h6){state=Failure;blocked=true;return;}
    auto h7=safetyhook::create_mid(base+altTorqueRva,onAltTorque);
    if(!h7){state=Failure;blocked=true;return;}
    state.store(Ready,std::memory_order_release);
    while(wanted.load(std::memory_order_acquire))Sleep(20);
    state.store(Off,std::memory_order_release);
}
DWORD WINAPI worker(void* module){
    try{run();}catch(...){state=Failure;blocked=true;}
    request.store(0,std::memory_order_release);
    if(state.load()==Connecting)state=Off;
    running.store(false,std::memory_order_release);
    FreeLibraryAndExitThread(static_cast<HMODULE>(module),0);
}
void start(uintptr_t base){
    image.store(base);wanted.store(true,std::memory_order_release);
    if(blocked.load()||running.exchange(true))return;
    state=Connecting;
    HMODULE mod=nullptr;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,reinterpret_cast<LPCWSTR>(&worker),&mod)){
        running=false;state=Failure;blocked=true;return;
    }
    HANDLE thread=CreateThread(nullptr,0,worker,mod,0,nullptr);
    if(thread)CloseHandle(thread);
    else{running=false;state=Failure;blocked=true;FreeLibrary(mod);}
}
}
void clear(){
    request.store(0,std::memory_order_release);
    if(owner.exchange(0,std::memory_order_acq_rel)){epoch.fetch_add(1);began=0;}
}
void stop(){clear();wanted.store(false,std::memory_order_release);}
void publish(bool enabled,uintptr_t base,uintptr_t box,uint32_t ecs,int type,float engagement,uint64_t now){
    if(!enabled||!base||!box||!ecs||!supportedType(type)||!std::isfinite(engagement)){clear();return;}
    const uint16_t q=quantize(engagement);
    const auto prior=request.load(std::memory_order_acquire);
    if(owner.load()!=box||ecsId.load()!=ecs||gearType.load()!=type||!prior||
       !recent(now,prior>>16,maxAge)||((uint16_t(prior)==0)!=(q==0))){
        request.store(0,std::memory_order_release);epoch.fetch_add(1);
        ecsId.store(ecs);gearType.store(type);owner.store(box,std::memory_order_release);began.store(now);
    }
    request.store((now<<16)|q,std::memory_order_release);
    start(base);
}
Diagnostics diagnostics(uint64_t now){
    Diagnostics d;d.state=state.load();d.type=gearType.load();
    const auto raw=request.load();const auto gen=epoch.load();const auto t=began.load();
    d.active=d.state==Ready&&owner.load()&&raw&&recent(now,raw>>16,maxAge);
    d.confirmed=d.active&&matchesProof(postProof.load(),gen,now)&&matchesProof(solveProof.load(),gen,now);
    d.openConfirmed=confirmedOpen(d.active,uint16_t(raw)==0,gen,now,t,postProof.load(),solveProof.load(),zeroProof.load());
    d.openAge=d.openConfirmed&&now>=t?now-t:0;
    d.postHits=postHits.load();d.flagHits=flagHits.load();d.solveHits=solveHits.load();d.torqueHits=torqueHits.load();
    d.zeroHits=zeroHits.load();d.resetHits=resetHits.load();d.corrected=corrected.load();
    d.lastPre=std::bit_cast<float>(lastPre.load());d.lastApplied=std::bit_cast<float>(lastApplied.load());
    d.lastTorque=std::bit_cast<float>(lastTorque.load());return d;
}
}
