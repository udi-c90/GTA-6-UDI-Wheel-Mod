#define NOMINMAX
#include "Persistence28.h"
#include <cassert>
#include <iostream>
int main(){
    wchar_t here[1024];assert(GetTempPathW(_countof(here),here));
    wchar_t file[1200];swprintf_s(file,L"%lsUDI_persist28_%lu.ini",here,GetCurrentProcessId());
    assert(WritePrivateProfileStringW(L"other",L"keep",L"123",file));
    assert(WritePrivateProfileStringW(L"shortcuts",L"menu",L"85:1",file));
    assert(WritePrivateProfileStringW(L"tuning",L"wheel_left",L"1234",file));
    assert(WritePrivateProfileStringW(L"tuning",L"head_tracking_enable",L"0",file));
    udiPersist28::Store<5> first(file);
    // Head toggle outside menu is persisted immediately, no explicit save.
    assert(first.set(0,L"head_tracking_enable",1));
    assert(first.set(1,L"hud_scale",80));
    assert(first.set(2,L"ffb_master",95));
    assert(!first.pending());
    udiPersist28::Store<5> second(file);
    assert(GetPrivateProfileIntW(L"tuning",L"head_tracking_enable",0,file)==1);
    assert(GetPrivateProfileIntW(L"tuning",L"hud_scale",100,file)==80);
    assert(GetPrivateProfileIntW(L"tuning",L"ffb_master",70,file)==95);
    assert(second.set(0,L"head_tracking_enable",0));
    assert(GetPrivateProfileIntW(L"tuning",L"head_tracking_enable",1,file)==0);
    // Confirmed calibration transaction retains all unrelated settings/sections.
    const wchar_t* keys[]={L"wheel_left",L"wheel_center",L"wheel_right"};
    int values[]={222,33333,64000};
    assert(second.calibration(keys,values,3));
    assert(GetPrivateProfileIntW(L"tuning",L"wheel_left",0,file)==222);
    assert(GetPrivateProfileIntW(L"tuning",L"wheel_center",0,file)==33333);
    assert(GetPrivateProfileIntW(L"tuning",L"wheel_right",0,file)==64000);
    assert(GetPrivateProfileIntW(L"tuning",L"ffb_master",0,file)==95);
    assert(GetPrivateProfileIntW(L"other",L"keep",0,file)==123);
    wchar_t b[32];GetPrivateProfileStringW(L"shortcuts",L"menu",L"",b,_countof(b),file);assert(!wcscmp(b,L"85:1"));
    // A failed write stays queued and retries, without losing the desired value.
    wchar_t folder[1120];swprintf_s(folder,L"%lsUDI_persist28_dir_%lu",here,GetCurrentProcessId());
    wchar_t delayed[1200];swprintf_s(delayed,L"%ls\\settings.ini",folder);
    udiPersist28::Store<2> retry(delayed);
    assert(!retry.set(0,L"head_tracking_enable",1)&&retry.pending());
    assert(retry.set(0,L"head_tracking_enable",0)==false&&retry.pending());
    assert(CreateDirectoryW(folder,nullptr));assert(retry.flush()&&!retry.pending());
    assert(GetPrivateProfileIntW(L"tuning",L"head_tracking_enable",99,delayed)==0);
    DeleteFileW(delayed);RemoveDirectoryW(folder);DeleteFileW(file);
    std::cout<<"Alpha28 persistence: immediate ON/OFF, restart, isolated config, atomic calibration, failed-write retry PASS\n";
}
