#pragma once
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <objbase.h>
#include <vector>
#include <memory>
#include <cstring>
#include <cstdio>
#include <cwchar>
#include "SetupEvent32.h"
#include "SetupLogic32.h"
#include "Paths31.h"
#include "DeviceName34.h"
#pragma comment(lib,"dinput8.lib")
#pragma comment(lib,"dxguid.lib")
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"user32.lib")
namespace udisetup32 {
namespace util {inline void log(const char*,...){}}
#include "RawDevice32.h"
inline bool configured(){wchar_t x[80]{};GUID g{};GetPrivateProfileStringW(L"devices",L"wheel_guid",L"",x,_countof(x),udipath31::hardware);return SUCCEEDED(CLSIDFromString(x,&g))&&!IsEqualGUID(g,GUID_NULL);}
enum Step {Waiting, Centered, LeftEnd, RightEnd, GasRest, GasFull, BrakeRest, BrakeFull, ClutchRest, ClutchFull, Neutral, G1,G2,G3,G4,G5,G6,G7, Reverse, Review};
struct Unit {GUID guid{};char name[120]{};std::unique_ptr<Device> dev;};
struct Wizard {
    std::unique_ptr<Event> event;
    IDirectInput8W* di=nullptr;HWND hwnd=nullptr;
    std::vector<Unit> units;
    std::vector<Axis> axes,base;std::vector<Button> down,baseButtons,used;
    Axis turn,accelerator,brake,clutch;
    int left=0,center=32768,right=65535,gasRest=65535,gasFull=0,brakeRest=65535,brakeFull=0,clutchRest=65535,clutchFull=0;
    int shifter=-1,gears[8]{-1,-1,-1,-1,-1,-1,-1,-1},step=Waiting;
    bool active=false,withoutClutch=false,ready=false;
    uint64_t nextPoll=0,waitStarted=0;
    char status[180]{};
    void msg(const char* x){strncpy_s(status,x,_TRUNCATE);}
    void closeDevices(){for(auto& u:units)if(u.dev)u.dev->close();units.clear();if(di){di->Release();di=nullptr;}if(hwnd){DestroyWindow(hwnd);hwnd=nullptr;}}
    void cancel(){closeDevices();if(event)event->end();event.reset();active=false;ready=false;}
    bool begin(){cancel();axes.clear();base.clear();down.clear();baseButtons.clear();used.clear();turn={};accelerator={};brake={};clutch={};withoutClutch=false;shifter=-1;for(int& g:gears)g=-1;step=Waiting;left=0;center=32768;right=65535;gasRest=brakeRest=clutchRest=65535;gasFull=brakeFull=clutchFull=0;nextPoll=0;waitStarted=GetTickCount64();event=std::make_unique<Event>(GetCurrentProcessId());if(!event->begin()){cancel();msg("Cannot suspend reader safely.");return false;}active=true;msg("Stopping reader and force feedback...");return true;}
    static BOOL CALLBACK collect(const DIDEVICEINSTANCEW* v,void* context){auto* w=static_cast<Wizard*>(context);if(w->units.size()>=24)return DIENUM_STOP;Unit u;u.guid=v->guidInstance;if(!udiname34::product(v->tszProductName,u.name))strcpy_s(u.name,"DirectInput device");u.dev=std::make_unique<Device>();w->units.push_back(std::move(u));return DIENUM_CONTINUE;}
    bool open(){
        closeDevices();HINSTANCE h=GetModuleHandleW(nullptr);hwnd=CreateWindowExW(WS_EX_TOOLWINDOW,L"STATIC",L"UDI Setup",WS_OVERLAPPEDWINDOW,0,0,1,1,nullptr,nullptr,h,nullptr);
        if(!hwnd||FAILED(DirectInput8Create(h,DIRECTINPUT_VERSION,IID_IDirectInput8W,reinterpret_cast<void**>(&di),nullptr))){closeDevices();return false;}
        if(FAILED(di->EnumDevices(DI8DEVCLASS_GAMECTRL,collect,this,DIEDFL_ATTACHEDONLY))){closeDevices();return false;}
        for(auto& u:units)if(!u.dev->open(di,u.guid,hwnd))u.dev.reset();
        for(const auto& u:units)if(u.dev)return true;closeDevices();return false;
    }
    bool poll(){
        axes.clear();down.clear();
        for(size_t i=0;i<units.size();++i){auto& u=units[i];if(!u.dev||!u.dev->poll())continue;for(const auto& o:u.dev->objects){const int id=DIDFT_GETINSTANCE(o.type);if(axis(o)){long v=0;if(u.dev->getAxisId(id,GUID_XAxis,v))axes.push_back({int(i),id,int(v)});}else if(button(o)){bool held=false;if(u.dev->getButton(id,held)&&held)down.push_back({int(i),id});}}}
        return !axes.empty();
    }
    void tick(uint64_t now){
        if(!active||now<nextPoll)return;nextPoll=now+100;
        if(step==Waiting){
            HANDLE mutex=OpenMutexW(SYNCHRONIZE,FALSE,udiraw::mutexName);
            if(mutex){CloseHandle(mutex);if(now-waitStarted>4000)msg("Waiting for reader to release devices. Esc cancels.");return;}
            if(!open()){msg("No connected DirectInput wheel. Connect it, then Enter to retry.");nextPoll=now+2000;return;}
            step=Centered;msg("Ready. Follow the prompts and press Enter.");
        }
        ready=poll();
    }
    const char* name(int i)const{return i>=0&&i<int(units.size())?units[size_t(i)].name:"Not selected";}
    const char* prompt()const{
        switch(step){case Waiting:return "Detecting controllers...";case Centered:return "Center wheel; release pedals; neutral shifter.";case LeftEnd:return "Turn steering wheel fully LEFT and hold.";case RightEnd:return "Turn steering wheel fully RIGHT and hold.";case GasRest:return "Center wheel; release all pedals.";case GasFull:return "Press accelerator fully and hold.";case BrakeRest:return "Release all pedals.";case BrakeFull:return "Press brake fully and hold.";case ClutchRest:return "Release all pedals. S = no clutch.";case ClutchFull:return "Press clutch fully and hold. S = skip.";case Neutral:return "Return shifter to neutral. S = no shifter.";case Review:return "Review detected devices. Enter saves.";default:return "Select requested gear and hold lever.";}}
    int gearNumber()const{return step>=G1&&step<=G7?step-G1+1:step==Reverse?-1:0;}
    void capture(){
        if(!active)return;
        if(step==Waiting){nextPoll=0;return;}if(step==Review)return;
        if(!poll()){msg("No fresh input. Check connection and retry.");return;}
        std::vector<Axis> exclude{turn,accelerator,brake};
        switch(step){
        case Centered:base=axes;step=LeftEnd;break;
        case LeftEnd:if(!pickAxis(base,axes,{},-1,turn,center)){msg("Move only the steering wheel. Enter to retry.");return;}left=turn.value;step=RightEnd;break;
        case RightEnd:{auto* v=find(axes,turn);if(!v||!steeringOK(left,center,v->value)){msg("Invalid travel. Hold opposite endpoint and retry.");return;}right=v->value;step=GasRest;break;}
        case GasRest:base=axes;step=GasFull;break;
        case GasFull:if(!pickAxis(base,axes,{turn},-1,accelerator,gasRest)){msg("Move only accelerator, fully. Enter to retry.");return;}gasFull=accelerator.value;step=BrakeRest;break;
        case BrakeRest:base=axes;step=BrakeFull;break;
        case BrakeFull:if(!pickAxis(base,axes,{turn,accelerator},accelerator.device,brake,brakeRest)){msg("Move only brake on same pedal device. Retry.");return;}brakeFull=brake.value;step=ClutchRest;break;
        case ClutchRest:base=axes;step=ClutchFull;break;
        case ClutchFull:if(!pickAxis(base,axes,exclude,accelerator.device,clutch,clutchRest)){msg("Press only clutch on pedal device, or S to skip.");return;}clutchFull=clutch.value;step=Neutral;break;
        case Neutral:baseButtons=down;step=G1;break;
        default:if(step>=G1&&step<=Reverse){Button b;if(!pickButton(baseButtons,down,used,shifter,b)){msg("Hold one unique gear button, or press S to skip.");return;}if(shifter<0)shifter=b.device;gears[step-G1]=b.id;used.push_back(b);++step;}break;}
        msg("Captured. Follow the next prompt.");
    }
    void skip(){
        if(step==ClutchRest||step==ClutchFull){withoutClutch=true;clutchRest=65535;clutchFull=0;step=Neutral;msg("Clutch skipped.");}
        else if(step==Neutral){shifter=-1;step=Review;msg("No H-shifter selected.");}
        else if(step>=G1&&step<=Reverse){++step;msg("Gear skipped.");}
    }
    bool valid()const{return step==Review&&turn.device>=0&&accelerator.device>=0&&brake.device==accelerator.device&&(withoutClutch||clutch.device==accelerator.device)&&steeringOK(left,center,right)&&pedalOK(gasRest,gasFull)&&pedalOK(brakeRest,brakeFull)&&pedalOK(clutchRest,clutchFull);}
    bool save(){
        if(!valid()){msg("Incomplete calibration; setup not saved.");return false;}
        wchar_t hp[1200]{},tp[1200]{},hb[1200]{},tb[1200]{};
        swprintf_s(hp,L"%ls.setup32.tmp",udipath31::hardware);swprintf_s(tp,L"%ls.setup32.tmp",udipath31::tuning);swprintf_s(hb,L"%ls.setup32.bak",udipath31::hardware);swprintf_s(tb,L"%ls.setup32.bak",udipath31::tuning);
        DeleteFileW(hp);DeleteFileW(tp);
        const bool oldH=GetFileAttributesW(udipath31::hardware)!=INVALID_FILE_ATTRIBUTES,oldT=GetFileAttributesW(udipath31::tuning)!=INVALID_FILE_ATTRIBUTES;
        if((oldH&&!CopyFileW(udipath31::hardware,hp,TRUE))||(oldT&&!CopyFileW(udipath31::tuning,tp,TRUE))){DeleteFileW(hp);DeleteFileW(tp);msg("Could not stage configuration.");return false;}
        // Preserve verified motor identity only if it matches the newly selected wheel.
        wchar_t prior[80]{},verified[80]{};
        GetPrivateProfileStringW(L"devices",L"ffb_verified_guid",L"",prior,_countof(prior),udipath31::hardware);

        GUID priorId{};
        if(SUCCEEDED(CLSIDFromString(prior,&priorId))&&IsEqualGUID(priorId,units[size_t(turn.device)].guid))wcscpy_s(verified,prior);
        auto write=[&](const wchar_t* f,const wchar_t* sec,const wchar_t* key,const wchar_t* value){return WritePrivateProfileStringW(sec,key,value,f)!=FALSE;};
        auto num=[&](const wchar_t* f,const wchar_t* sec,const wchar_t* key,int value){wchar_t b[24];swprintf_s(b,L"%d",value);return write(f,sec,key,b);};
        auto dev=[&](const wchar_t* key,int i,const wchar_t* alias){wchar_t b[80]{};return write(hp,L"devices",key,alias?alias:(StringFromGUID2(units[size_t(i)].guid,b,_countof(b))?b:L""));};
        bool ok=dev(L"wheel_guid",turn.device,nullptr)&&dev(L"pedal_guid",accelerator.device,accelerator.device==turn.device?L"wheel":nullptr)&&dev(L"shifter_guid",shifter,shifter<0?L"none":nullptr)&&write(hp,L"devices",L"ffb_verified_guid",verified);
        ok=num(hp,L"axes",L"wheel",turn.id)&&num(hp,L"axes",L"gas",accelerator.id)&&num(hp,L"axes",L"brake",brake.id)&&num(hp,L"axes",L"clutch",withoutClutch?-2:clutch.id)&&ok;
        for(int i=0;i<8;i++){wchar_t key[20];if(i==7)wcscpy_s(key,L"reverse");else swprintf_s(key,L"gear%d",i+1);ok=num(hp,L"shifter",key,gears[i])&&ok;}
        const wchar_t* keys[]={L"wheel_left",L"wheel_center",L"wheel_right",L"wheel_invert",L"gas_rest",L"gas_full",L"brake_rest",L"brake_full",L"clutch_rest",L"clutch_full"};
        const int vals[]={std::min(left,right),center,std::max(left,right),left>right,gasRest,gasFull,brakeRest,brakeFull,clutchRest,clutchFull};
        for(int i=0;i<10;i++)ok=num(tp,L"tuning",keys[i],vals[i])&&ok;if(!verified[0])ok=num(tp,L"tuning",L"ffb_confirmed_session",0)&&ok;
        WritePrivateProfileStringW(nullptr,nullptr,nullptr,hp);WritePrivateProfileStringW(nullptr,nullptr,nullptr,tp);
        // Keep rollback copies until both atomic replacements succeed.
        if(ok&&oldH)ok=CopyFileW(udipath31::hardware,hb,FALSE)!=FALSE;
        if(ok&&oldT)ok=CopyFileW(udipath31::tuning,tb,FALSE)!=FALSE;
        bool tMoved=false,hMoved=false;
        if(ok){tMoved=MoveFileExW(tp,udipath31::tuning,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;ok=tMoved;}
        if(ok){hMoved=MoveFileExW(hp,udipath31::hardware,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;ok=hMoved;}
        if(!ok){if(tMoved){if(oldT)CopyFileW(tb,udipath31::tuning,FALSE);else DeleteFileW(udipath31::tuning);}if(hMoved){if(oldH)CopyFileW(hb,udipath31::hardware,FALSE);else DeleteFileW(udipath31::hardware);}DeleteFileW(hp);DeleteFileW(tp);msg("Save failed; previous settings retained. Retry.");return false;}
        WritePrivateProfileStringW(nullptr,nullptr,nullptr,udipath31::hardware);WritePrivateProfileStringW(nullptr,nullptr,nullptr,udipath31::tuning);msg("Hardware setup saved.");return true;
    }
};
}
