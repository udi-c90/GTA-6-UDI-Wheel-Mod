// UDI Native Wheel raw hardware reader 1.0-alpha.
// Standalone DirectInput reader only; it cannot send commands to GTA or create a virtual controller.
#define DIRECTINPUT_VERSION 0x0800
#define NOMINMAX
#include <windows.h>
#include "Paths31.h"
#include "SetupEvent32.h"
#include <dinput.h>
#include <objbase.h>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <vector>
#include <memory>
#include <Xinput.h>
#include "ButtonBridge.h"
#include "DeviceName34.h"
#pragma comment(lib,"xinput9_1_0.lib")
#include <algorithm>
#include <cwchar>
#include "WheelBridge.h"
#include "FfbProtocol7.h"
#pragma comment(lib,"dinput8.lib")
#pragma comment(lib,"dxguid.lib")
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"user32.lib")
namespace util {
FILE* file=nullptr;
void log(const char* fmt,...){
    char msg[512]{};va_list args;va_start(args,fmt);vsnprintf(msg,sizeof(msg),fmt,args);va_end(args);
    printf("%s\n",msg);fflush(stdout);
    if(file){fprintf(file,"%llu %s\n",(unsigned long long)GetTickCount64(),msg);fflush(file);}
}
}
namespace {
constexpr const wchar_t* ini=udipath31::hardware;
constexpr const wchar_t* root=udipath31::root;
GUID wheelGuid{},shiftGuid{},pedalGuid{};bool verifiedWheel=false,noShifter=false;
int wheelAxis=-1,gasAxis=-1,brakeAxis=-1,clutchAxis=-1;
bool separatePedals(){return !IsEqualGUID(pedalGuid,wheelGuid);}
bool separateShifter(){return !noShifter&&!IsEqualGUID(shiftGuid,wheelGuid)&&!IsEqualGUID(shiftGuid,pedalGuid);}
int buttons[8]{0,1,2,3,4,5,6,7};
volatile LONG stopping=0;
BOOL WINAPI control(DWORD kind){
    if(kind==CTRL_C_EVENT||kind==CTRL_BREAK_EVENT||kind==CTRL_CLOSE_EVENT||kind==CTRL_LOGOFF_EVENT||kind==CTRL_SHUTDOWN_EVENT){
        InterlockedExchange(&stopping,1);return TRUE;
    }return FALSE;
}
bool refreshVerifiedWheel(){wchar_t v[128]{};GUID g{};GetPrivateProfileStringW(L"devices",L"ffb_verified_guid",L"",v,_countof(v),ini);verifiedWheel=SUCCEEDED(CLSIDFromString(v,&g))&&IsEqualGUID(g,wheelGuid);return verifiedWheel;}
bool config(){
    wchar_t a[128]{},b[128]{},ped[128]{};
    GetPrivateProfileStringW(L"devices",L"wheel_guid",L"",a,_countof(a),ini);
    GetPrivateProfileStringW(L"devices",L"pedal_guid",L"wheel",ped,_countof(ped),ini);
    GetPrivateProfileStringW(L"devices",L"shifter_guid",L"none",b,_countof(b),ini);
    if(FAILED(CLSIDFromString(a,&wheelGuid))||IsEqualGUID(wheelGuid,GUID_NULL))return false;
    if(!_wcsicmp(ped,L"wheel"))pedalGuid=wheelGuid;else if(FAILED(CLSIDFromString(ped,&pedalGuid))||IsEqualGUID(pedalGuid,GUID_NULL))return false;
    noShifter=!_wcsicmp(b,L"none")||!b[0];shiftGuid={};
    if(!noShifter&&(FAILED(CLSIDFromString(b,&shiftGuid))||IsEqualGUID(shiftGuid,GUID_NULL)))return false;
    wheelAxis=int(GetPrivateProfileIntW(L"axes",L"wheel",-1,ini));
    gasAxis=int(GetPrivateProfileIntW(L"axes",L"gas",-1,ini));
    brakeAxis=int(GetPrivateProfileIntW(L"axes",L"brake",-1,ini));
    clutchAxis=int(GetPrivateProfileIntW(L"axes",L"clutch",-1,ini));
    if(wheelAxis< -1||wheelAxis>65535||gasAxis< -1||gasAxis>65535||brakeAxis< -1||brakeAxis>65535||clutchAxis< -2||clutchAxis>65535)return false;
    wchar_t verifiedText[128]{};GUID verified{};GetPrivateProfileStringW(L"devices",L"ffb_verified_guid",L"",verifiedText,_countof(verifiedText),ini);
    verifiedWheel=SUCCEEDED(CLSIDFromString(verifiedText,&verified))&&IsEqualGUID(verified,wheelGuid);
    for(int i=0;i<8;i++){
        wchar_t key[20]{},value[20]{},def[20]{};
        if(i==7)wcscpy_s(key,L"reverse");else swprintf_s(key,L"gear%d",i+1);
        swprintf_s(def,L"%d",i);GetPrivateProfileStringW(L"shifter",key,def,value,_countof(value),ini);
        wchar_t* end=nullptr;long n=wcstol(value,&end,10);
        if(end==value||*end||n< -1||n>127)return false;
        buttons[i]=int(n);for(int j=0;j<i;j++)if(buttons[i]>=0&&buttons[j]==buttons[i])return false;
    }return true;
}
// Verified in the v0.5.1 standalone DirectInput diagnostic; same object/data-format logic.
#include "RawDevice32.h"
struct Hardware {
    IDirectInput8W* di=nullptr;
    HWND hwnd=nullptr;
    Device wheel,pedals,shifter;
    Device& pedalDevice(){return separatePedals()?pedals:wheel;}
    Device& shiftDevice(){return separateShifter()?shifter:IsEqualGUID(shiftGuid,wheelGuid)?wheel:pedalDevice();}
    void close(){wheel.close();pedals.close();shifter.close();if(di){di->Release();di=nullptr;}if(hwnd){DestroyWindow(hwnd);hwnd=nullptr;}}
    bool open(){
        close();
        HINSTANCE owner=GetModuleHandleW(nullptr);
        hwnd=CreateWindowExW(WS_EX_TOOLWINDOW,L"STATIC",L"UDI Raw Input",WS_OVERLAPPEDWINDOW,0,0,1,1,nullptr,nullptr,owner,nullptr);
        if(!hwnd){util::log("Cannot create DirectInput window: %lu",GetLastError());return false;}
        HRESULT hr=DirectInput8Create(owner,DIRECTINPUT_VERSION,IID_IDirectInput8W,reinterpret_cast<void**>(&di),nullptr);
        if(FAILED(hr)){util::log("DirectInput8Create failed %08lX",(unsigned long)hr);close();return false;}
        if(!wheel.open(di,wheelGuid,hwnd)){util::log("Configured steering wheel open failed");close();return false;}
        DIDEVICEINSTANCEW wheelInfo{};wheelInfo.dwSize=sizeof wheelInfo;char name[120]{};if(SUCCEEDED(wheel.d->GetDeviceInfo(&wheelInfo))&&udiname34::product(wheelInfo.tszProductName,name))util::log("Detected steering wheel: %s",name);else util::log("Steering wheel: product name unavailable");if(separatePedals()&&!pedals.open(di,pedalGuid,hwnd)){util::log("Pedal device open failed");close();return false;}
        if(separateShifter()&&!shifter.open(di,shiftGuid,hwnd)){util::log("H-shifter open failed");close();return false;}
        return true;
    }
    bool read(udiraw::Packet& p){
        p.flags=0;p.gearMask=0;long x,y,z,c;
        if(!wheel.poll()||!wheel.getAxisId(wheelAxis,GUID_XAxis,x))return false;
        auto& pd=pedalDevice();if(separatePedals()&&!pd.poll())return false;
        if(!pd.getAxisId(brakeAxis,GUID_YAxis,y)||!pd.getAxisId(gasAxis,GUID_RzAxis,z)||!pd.getAxisId(clutchAxis,GUID_Slider,c))return false;
        p.wheel=x;p.gas=z;p.brake=y;p.clutch=c;p.flags=udiraw::wheelReady;
        if(!noShifter){
            auto& sd=shiftDevice();if(separateShifter()&&!sd.poll())return false;
            for(int i=0;i<8;i++){if(buttons[i]<0)continue;bool down=false;if(!sd.getButton(buttons[i],down))return false;if(down)p.gearMask|=1u<<i;}
        }
        p.flags|=udiraw::shifterReady;return true;
    }
};
#include "HardwareSetup31.h"
#include "FfbDevice7.h"
#include "ButtonDevices.h"
}
int wmain(int argc,wchar_t** argv){
    if(!udipath31::init(nullptr,false)){fwprintf(stderr,L"Cannot determine UDI Wheel Mod location.\n");return 9;}
    if(argc==1||(argc==2&&wcscmp(argv[1],L"--setup")==0))return setupHardware31();
    HANDLE parent=nullptr;DWORD gamePID=0;
    if(argc==3&&wcscmp(argv[1],L"--game-pid")==0){wchar_t* end=nullptr;unsigned long pid=wcstoul(argv[2],&end,10);if(!pid||!end||*end||!(parent=OpenProcess(SYNCHRONIZE,FALSE,pid)))return 8;gamePID=DWORD(pid);}
    udisetup32::Event setupEvent(gamePID);
    const bool probe=argc==2&&wcscmp(argv[1],L"--ffb-probe")==0;
    const bool test=probe||(argc==2&&wcscmp(argv[1],L"--test")==0);bool probeOK=false;
    SetConsoleTitleW(L"UDI Native Wheel - Raw Input (no controller emulation)");
    SetConsoleCtrlHandler(control,TRUE);
    wchar_t log[1024]{};swprintf_s(log,L"%lsraw_reader_%lu_%llu.txt",root,GetCurrentProcessId(),(unsigned long long)GetTickCount64());
    util::file=_wfopen(log,L"w");
    util::log("UDI WHEEL INPUT v0.9.1 FFB + buttons | DirectInput only, no Xbox emulation | Ctrl+C to stop");
    if(!config()){util::log("Hardware setup required. Open UDI menu in game.");return 2;}
    HANDLE mutex=CreateMutexW(nullptr,TRUE,udiraw::mutexName);
    DWORD mutexError=GetLastError();
    if(!mutex||mutexError==ERROR_ALREADY_EXISTS){
        util::log("A UDI raw reader is already running, or the writer mutex is unavailable.");if(mutex)CloseHandle(mutex);return 3;
    }
    HANDLE file=CreateFileW(bridge::path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE){util::log("Cannot open packet file: %lu",GetLastError());ReleaseMutex(mutex);CloseHandle(mutex);return 4;}
    HANDLE mapped=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(udiraw::Shared),udiraw::mappingName);
    auto* shared=mapped?static_cast<udiraw::Shared*>(MapViewOfFile(mapped,FILE_MAP_WRITE,0,0,sizeof(udiraw::Shared))):nullptr;
    if(shared)ZeroMemory(shared,sizeof(*shared));
    util::log(shared?"Raw axes: shared memory primary, file fallback":"Raw axes: shared memory unavailable, file fallback");
    udiraw::Packet packet;packet.writerPid=GetCurrentProcessId();
    uint64_t fileAt=0;uint32_t prevFlags=~0u;
    auto send=[&](uint32_t flags){
        packet.flags=flags;packet.tickMs=GetTickCount64();++packet.sample;
        if(shared)udiraw::publish(shared,packet);
        // Keep compatibility with older readers without putting a file write on every 8ms input tick.
        if(!shared||flags!=prevFlags||packet.tickMs-fileAt>=40){
            fileAt=packet.tickMs;prevFlags=flags;
            if(!bridge::write(file,packet)&&!shared){util::log("Bridge file write failed: %lu",GetLastError());InterlockedExchange(&stopping,1);}
        }
    };
    send(0);
    Hardware hw;ForceMotor motor;ExtraButtons buttonsBridge;
    ULONGLONG born=GetTickCount64(),retryAt=0,openedAt=0,lastPrint=0;bool opened=false,lastReady=false,everReady=false;
    for(;;){
        if(InterlockedCompareExchange(&stopping,0,0)||setupEvent.active()||(parent&&WaitForSingleObject(parent,0)!=WAIT_TIMEOUT))break;
        ULONGLONG now=GetTickCount64();if(test&&now-born>=7000)break;
        MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
        if(!opened&&now>=retryAt){opened=hw.open();openedAt=now;retryAt=now+1200;if(opened)util::log("Devices opened. Waiting for fresh hardware samples.");}
        bool valid=false;
        if(opened){
            valid=hw.read(packet);
            if(!valid){send(0);motor.stop("hardware lost");buttonsBridge.closeDevices();hw.close();opened=false;retryAt=now+1000;util::log("Device sample lost; retrying.");}
        }
        // Do not publish the driver's initial midpoint placeholder as a valid sample.
        bool ready=valid&&now-openedAt>=550;
        send(ready?(udiraw::wheelReady|udiraw::shifterReady):0);
        if(probe&&ready){probeOK=motor.zeroProbe(hw);break;}
        if(!test)motor.tick(hw,ready,packet.wheel,now);
        buttonsBridge.tick(hw,ready,now,!motor.effect);
        if(ready!=lastReady){util::log(ready?"READY - both devices available; game may activate.":"NOT READY - game will disarm.");lastReady=ready;}
        if(ready){everReady=true;if(!lastPrint||now-lastPrint>=1000){lastPrint=now;
            util::log("Raw wheel=%ld gas=%ld brake=%ld clutch=%ld | Gear=%d mask=0x%02X",
                (long)packet.wheel,(long)packet.gas,(long)packet.brake,(long)packet.clutch,udiraw::gear(packet.gearMask),packet.gearMask);}}
        Sleep(8);
    }
    send(0);buttonsBridge.tick(hw,false,GetTickCount64(),false);buttonsBridge.close();motor.close();hw.close();if(shared)UnmapViewOfFile(shared);if(mapped)CloseHandle(mapped);CloseHandle(file);ReleaseMutex(mutex);CloseHandle(mutex);
    if(parent)CloseHandle(parent);
    util::log("Reader stopped. No game controls are held.");if(util::file)fclose(util::file);
    return probe?(probeOK?0:7):(test&&!everReady?6:0);
}
