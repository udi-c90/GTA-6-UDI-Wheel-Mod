#define NOMINMAX
#include <windows.h>
#include <safetyhook.hpp>
#include "RevAudio27.h"
#include <cassert>
#include <cstring>
#include <iostream>
void first(SafetyHookContext& c){c.xmm0.f32[0]=udiAudio27::audioLoad(c.xmm0.f32[0],.8f);}
void second(SafetyHookContext& c){c.xmm0.f32[0]=udiAudio27::audioLoad(c.xmm0.f32[0],.9f);}
int main(){
    // Standalone synthetic register-to-buffer stores; no GTA process required.
    // Microsoft x64 ABI: buffer in RCX, second float argument in XMM1.
    const unsigned char code[]={0x0f,0x28,0xc1,0xf3,0x0f,0x11,0x01,0x90,
        0x0f,0x28,0xc1,0xf3,0x0f,0x11,0x41,0x04,0xc3,0x90,0x90,0x90,0x90,0x90,0x90};
    void* page=VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);assert(page);
    auto* p=static_cast<unsigned char*>(page);memcpy(p,code,sizeof code);FlushInstructionCache(GetCurrentProcess(),page,4096);
    auto fn=reinterpret_cast<void(*)(float*,float)>(p);
    float samples[]={0,0,123};
    fn(samples,.1f);assert(samples[0]==.1f&&samples[1]==.1f&&samples[2]==123);
    {
      auto a=safetyhook::create_mid(p+3,first);assert(bool(a));
      auto b=safetyhook::create_mid(p+11,second);assert(bool(b));
      fn(samples,.1f);assert(samples[0]==.8f&&samples[1]==.9f&&samples[2]==123);
      fn(samples,.95f);assert(samples[0]==.95f&&samples[1]==.95f&&samples[2]==123);
    }
    fn(samples,.11f);assert(samples[0]==.11f&&samples[1]==.11f&&samples[2]==123);
    assert(memcmp(p,code,sizeof code)==0);VirtualFree(page,0,MEM_RELEASE);
    std::cout<<"Audio27 mid-hook: actual register-only callbacks, unaffected neighbor and unhook restoration PASS\n";
}
