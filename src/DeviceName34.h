#pragma once
#include "ButtonBridge.h"
#include <objbase.h>
#include <cstdio>
namespace udiname34 {
template<size_t N> bool product(const wchar_t* name,char (&out)[N]){
    static_assert(N>=2);out[0]=0;if(!name||!name[0])return false;
    char utf[4*MAX_PATH+1]{};
    int n=WideCharToMultiByte(CP_UTF8,0,name,-1,utf,int(sizeof utf),nullptr,nullptr);
    if(n<=1)return false;
    size_t len=size_t(n-1);if(len>=N){len=N-1;while(len&&(static_cast<unsigned char>(utf[len])&0xC0)==0x80)--len;}
    for(size_t i=0;i<len;++i){unsigned char c=static_cast<unsigned char>(utf[i]);out[i]=(c<32||c==127)?' ':utf[i];}
    out[len]=0;return len!=0;
}
inline GUID configured(const wchar_t* path){
    wchar_t b[80]{};GUID id{};GetPrivateProfileStringW(L"devices",L"wheel_guid",L"",b,_countof(b),path);
    if(FAILED(CLSIDFromString(b,&id)))return GUID{};return id;
}
template<size_t N> bool selected(const udibtn::Packet& p,uint64_t now,uint32_t writer,const GUID& wheel,char (&out)[N]){
    out[0]=0;if(udibtn::equal(wheel,GUID{})||!udibtn::fresh(p,now,writer))return false;
    const auto* d=udibtn::find(p,wheel);if(!d||!d->name[0]||!memchr(d->name,0,sizeof d->name)||!strcmp(d->name,"DirectInput"))return false;
    strncpy_s(out,d->name,_TRUNCATE);return out[0]!=0;
}
}
