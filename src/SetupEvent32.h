#pragma once
#include <windows.h>
#include <cwchar>
namespace udisetup32 {
struct Event {
    HANDLE h=nullptr;
    explicit Event(DWORD pid=0){if(pid){wchar_t n[96]{};swprintf_s(n,L"Local\\UDI_WheelSetup32_%lu",pid);h=CreateEventW(nullptr,TRUE,FALSE,n);}}
    ~Event(){if(h)CloseHandle(h);}
    Event(const Event&)=delete;Event& operator=(const Event&)=delete;
    bool active()const{return h&&WaitForSingleObject(h,0)==WAIT_OBJECT_0;}
    bool begin(){return h&&SetEvent(h);}
    void end(){if(h)ResetEvent(h);}
};
}
