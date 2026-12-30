#pragma once
#include "Paths31.h"
#include "ButtonBridge.h"
#include <cstdio>
#include <cwchar>
#include <cwctype>
namespace udimap {
enum Action{ModeNext,Emergency,MenuToggle,Handbrake,Horn,EngineToggle,SignalLeft,SignalRight,Hazards,Headlights,HighBeam,InteriorLight,ToggleControl,LookLeft,LookRight,LookBack,ShiftUp,ShiftDown,Count};
inline constexpr const char* labels[Count]={"Cycle transmission mode","Emergency wheel OFF","Toggle UDI menu","Handbrake (hold)","Horn (hold)","Start / stop engine","Left indicator","Right indicator","Hazard lights","Headlights","High beams","Interior light","Wheel control ON/OFF","Look left (hold)","Look right (hold)","Look back (hold)","Paddle shift up (+)","Paddle shift down (-)"};
inline constexpr const wchar_t* keys[Count]={L"cycle_mode",L"emergency_off",L"toggle_menu",L"handbrake",L"horn",L"engine_toggle",L"signal_left",L"signal_right",L"hazards",L"headlights",L"high_beam",L"interior_light",L"toggle_control",L"look_left",L"look_right",L"look_back",L"paddle_shift_up",L"paddle_shift_down"};
inline constexpr const wchar_t* ini=udipath31::bindings;
inline bool validKey(int vk){return (vk>=0x08&&vk<=0xFE&&vk!=VK_CANCEL&&vk!=VK_BACK&&vk!=VK_RETURN&&vk!=VK_ESCAPE&&vk!=VK_DELETE&&vk!=VK_SHIFT&&vk!=VK_CONTROL&&vk!=VK_MENU&&vk!=VK_LSHIFT&&vk!=VK_RSHIFT&&vk!=VK_LCONTROL&&vk!=VK_RCONTROL&&vk!=VK_LMENU&&vk!=VK_RMENU&&vk!=VK_LWIN&&vk!=VK_RWIN);}
struct Binding{GUID id{};int button=-1;int vk=0;};
inline void encode(const Binding& b,wchar_t* out,size_t n){
    if(b.vk){swprintf_s(out,n,L"KEY:%d",b.vk);return;}
    if(b.button<0){wcscpy_s(out,n,L"");return;}
    auto q=reinterpret_cast<const unsigned char*>(&b.id);wchar_t x[33]{};
    for(int i=0;i<16;++i)swprintf_s(x+i*2,33-i*2,L"%02X",q[i]);
    swprintf_s(out,n,L"%ls:%d",x,b.button);
}
inline bool decode(const wchar_t* s,Binding& b){
    b={};b.button=-1;
    if(wcsncmp(s,L"KEY:",4)==0){wchar_t* end=nullptr;long vk=wcstol(s+4,&end,10);if(!end||*end||!validKey(int(vk)))return false;b.vk=int(vk);return true;}
    if(wcslen(s)<34||s[32]!=L':')return false;
    auto q=reinterpret_cast<unsigned char*>(&b.id);
    for(int i=0;i<16;++i){wchar_t x[3]{s[i*2],s[i*2+1],0};wchar_t* end=nullptr;unsigned long v=wcstoul(x,&end,16);if(end!=x+2||v>255||!iswxdigit(x[0])||!iswxdigit(x[1]))return false;q[i]=static_cast<unsigned char>(v);}
    wchar_t* end=nullptr;long n=wcstol(s+33,&end,10);if(!end||*end||n<0||n>=udibtn::bitCount)return false;
    b.button=int(n);return true;
}
struct Mapper{
    HANDLE file=INVALID_HANDLE_VALUE;uint64_t retry=0,deadline=0;
    udibtn::Packet current{},previous{};bool ready=false,baseline=false;
    bool pressed[Count]{},held[Count]{},prevKey[Count]{};bool keyBaseline=false;Binding binding[Count]{};
    int capture=-1;const char* status="Enter to bind | Delete to clear";
    void load(){for(int i=0;i<Count;i++){wchar_t v[96]{};GetPrivateProfileStringW(L"bindings",keys[i],L"",v,_countof(v),ini);decode(v,binding[i]);}}
    bool save(int a,const Binding& b){wchar_t v[96]{};encode(b,v,_countof(v));if(!WritePrivateProfileStringW(L"bindings",keys[a],v,ini))return false;binding[a]=b;return true;}
    void begin(int a,uint64_t now){capture=a;deadline=now+10000;status="Press a controller button or keyboard key";}
    bool captureKey(int vk){
        if(capture<0||!validKey(vk))return false;
        for(int k=0;k<Count;k++)if(k!=capture&&binding[k].vk==vk){status="Already mapped; clear old binding first";capture=-1;keyBaseline=false;return true;}
        Binding b{};b.vk=vk;status=save(capture,b)?"Keyboard key mapped and saved":"Cannot save mapping";capture=-1;keyBaseline=false;return true;
    }
    void cancel(){capture=-1;keyBaseline=false;status="Enter to bind | Delete to clear";}
    void clear(int a){if(a>=0&&a<Count){Binding b{};if(save(a,b))status="Binding cleared";else status="Cannot save mapping";}}
    void update(uint64_t now,uint32_t pid,bool allowed){
        memset(pressed,0,sizeof pressed);memset(held,0,sizeof held);
        if(!allowed){ready=false;previous={};current={};baseline=keyBaseline=false;if(capture>=0){capture=-1;status="Capture cancelled: no focus";}return;}
        if(capture>=0&&now>deadline){capture=-1;status="Capture timed out";keyBaseline=false;}
        if(file==INVALID_HANDLE_VALUE&&now>=retry){file=udibtn::open(false);retry=now+350;}
        udibtn::Packet p{};bool ok=file!=INVALID_HANDLE_VALUE&&udibtn::read(file,p)&&udibtn::fresh(p,GetTickCount64(),pid);
        bool edge=false;
        if(!ok){ready=false;previous={};current={};baseline=false;}
        else {
            ready=true;
            if(!baseline||p.pid!=current.pid){current=previous=p;baseline=true;}
            else if(p.seq!=current.seq){previous=current;current=p;edge=true;}
        }
        if(capture>=0){
            if(edge){
                int found=-1;GUID id{};bool multi=false;
                for(unsigned i=0;i<current.count;i++){
                    auto& d=current.dev[i];auto old=udibtn::find(previous,d.id);
                    if(!old)continue;
                    for(unsigned j=0;j<udibtn::bitCount;j++)if(udibtn::down(d,j)&&!udibtn::down(*old,j)){
                        if(found>=0){multi=true;continue;}id=d.id;found=int(j);
                    }
                }
                if(found>=0){
                    for(int k=0;k<Count;k++)if(k!=capture&&!binding[k].vk&&binding[k].button==found&&udibtn::equal(binding[k].id,id)){status="Already mapped; clear old binding first";capture=-1;keyBaseline=false;return;}
                    Binding b{id,found};status=save(capture,b)?(multi?"Mapped first detected button":"Mapped and saved"):"Cannot save mapping";capture=-1;
                }
            }
            keyBaseline=false;return;
        }
        for(int i=0;i<Count;i++){
            const auto& b=binding[i];
            if(b.vk){
                bool down=(GetAsyncKeyState(b.vk)&0x8000)!=0;
                held[i]=down;pressed[i]=keyBaseline&&down&&!prevKey[i];prevKey[i]=down;
            }else if(ready&&b.button>=0){
                auto old=udibtn::find(previous,b.id);
                held[i]=udibtn::down(current,b.id,b.button);
                pressed[i]=edge&&held[i]&&old&&!udibtn::down(*old,b.button);
            }
        }
        keyBaseline=true;
    }
    bool isHeld(int i)const{return capture<0&&held[i];}
    void describe(int i,char* out,size_t n)const{
        auto& b=binding[i];
        if(b.vk){
            UINT sc=MapVirtualKeyW(b.vk,MAPVK_VK_TO_VSC);
            LONG param=LONG(sc<<16);
            if(b.vk==VK_LEFT||b.vk==VK_RIGHT||b.vk==VK_UP||b.vk==VK_DOWN||b.vk==VK_INSERT||b.vk==VK_HOME||b.vk==VK_END||b.vk==VK_PRIOR||b.vk==VK_NEXT||b.vk==VK_DIVIDE)param|=1L<<24;
            char name[32]{};if(GetKeyNameTextA(param,name,sizeof name)>0)snprintf(out,n,"Key %.20s",name);else snprintf(out,n,"Key VK %d",b.vk);return;
        }
        auto dev=udibtn::find(current,b.id);
        if(b.button<0){strcpy_s(out,n,"--");return;}
        if(!dev){snprintf(out,n,"Missing B%d",b.button+1);return;}
        if(b.button>=128)snprintf(out,n,"%.10s H%d-%d",dev->name,(b.button-128)/4+1,(b.button-128)%4);
        else snprintf(out,n,"%.11s B%d",dev->name,b.button+1);
    }
    void close(){if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);file=INVALID_HANDLE_VALUE;}
};
}
