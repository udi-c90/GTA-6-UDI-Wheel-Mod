#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <algorithm>
namespace udimouse {
constexpr uint32_t mouseMagic=0x32334d55u,mouseVersion=1;
struct alignas(8) Packet {
    uint32_t magic=mouseMagic,version=mouseVersion,size=sizeof(Packet),gamePid=0,writerPid=0;
    volatile LONG sequence=0;
    uint64_t heartbeat=0;
    int64_t totalX=0,totalY=0;
    uint64_t events=0;
    uint32_t capture=0,ready=0;
};
static_assert(sizeof(Packet)==64);
inline void names(DWORD pid,wchar_t (&map)[96],wchar_t (&event)[96]){
    swprintf_s(map,L"Local\\UDI_CameraMouse23_%lu",(unsigned long)pid);
    swprintf_s(event,L"Local\\UDI_CameraMouse23_active_%lu",(unsigned long)pid);
}
inline bool snapshot(const Packet* shared,Packet& out){
    if(!shared)return false;
    for(int k=0;k<3;++k){
        LONG a=shared->sequence;if(a&1)continue;
        MemoryBarrier();std::memcpy(&out,shared,sizeof out);MemoryBarrier();
        LONG b=shared->sequence;if(a==b&&!(b&1))return true;
    }
    return false;
}
struct Delta {float x=0,y=0;bool live=false;};
struct Reader {
    HANDLE mapping=nullptr,activeEvent=nullptr,process=nullptr;const Packet* view=nullptr;
    DWORD gamePid=0,writer=0;
    uint64_t retryAt=0,lastHeartbeat=0,events=0;
    int64_t x=0,y=0;
    bool baseline=false,wasCapture=false,eventOn=false;
    int state=0; // 0 off, 1 waiting, 2 raw ready, 3 native fallback
    void closeMap(){
        if(view)UnmapViewOfFile(view);
        if(mapping)CloseHandle(mapping);
        view=nullptr;mapping=nullptr;baseline=wasCapture=false;writer=0;
    }
    void close(){
        if(activeEvent){ResetEvent(activeEvent);CloseHandle(activeEvent);activeEvent=nullptr;}
        if(process){CloseHandle(process);process=nullptr;}
        closeMap();eventOn=false;state=0;
    }
    void event(bool on){
        if(activeEvent&&on!=eventOn){if(on)SetEvent(activeEvent);else ResetEvent(activeEvent);eventOn=on;}
    }
    bool open(uint64_t now,bool prepare,const wchar_t* exe,DWORD pid){
        if(!gamePid)gamePid=pid;
        wchar_t map[96],signal[96];names(gamePid,map,signal);
        if(!activeEvent){activeEvent=CreateEventW(nullptr,TRUE,FALSE,signal);eventOn=false;}
        if(view)return true;
        if(!activeEvent||!prepare||now<retryAt)return false;
        retryAt=now+500;
        mapping=OpenFileMappingW(FILE_MAP_READ,FALSE,map);
        if(mapping){view=static_cast<const Packet*>(MapViewOfFile(mapping,FILE_MAP_READ,0,0,sizeof(Packet)));if(view)return true;CloseHandle(mapping);mapping=nullptr;}
        if(process&&WaitForSingleObject(process,0)!=WAIT_TIMEOUT){CloseHandle(process);process=nullptr;}
        if(!process&&exe&&GetFileAttributesW(exe)!=INVALID_FILE_ATTRIBUTES){
            wchar_t command[1024];swprintf_s(command,L"\"%ls\" --game-pid %lu",exe,(unsigned long)gamePid);
            STARTUPINFOW si{};si.cb=sizeof si;PROCESS_INFORMATION pi{};
            if(CreateProcessW(exe,command,nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi)){CloseHandle(pi.hThread);process=pi.hProcess;}
            retryAt=now+1000;
        }
        return false;
    }
    Delta poll(bool prepare,bool capture,uint64_t now,const wchar_t* exe,DWORD pid){
        if(!prepare){event(false);baseline=wasCapture=false;state=0;return {};}
        const bool opened=open(now,prepare,exe,pid);event(capture);
        if(!opened){state=1;return {};}
        Packet p{};
        if(!snapshot(view,p)){state=1;return {};}
        if(p.magic!=mouseMagic||p.version!=mouseVersion||p.size!=sizeof(Packet)||p.gamePid!=pid||!p.ready||now<p.heartbeat||now-p.heartbeat>750){
            if(p.heartbeat&&now>=p.heartbeat&&now-p.heartbeat>1000){closeMap();retryAt=now+500;}
            state=1;return {};
        }
        lastHeartbeat=p.heartbeat;events=p.events;
        if(!baseline||writer!=p.writerPid||!capture||!p.capture||!wasCapture){
            writer=p.writerPid;x=p.totalX;y=p.totalY;baseline=true;wasCapture=capture&&p.capture;state=2;return {0,0,capture&&p.capture};
        }
        const int64_t dx=p.totalX-x,dy=p.totalY-y;x=p.totalX;y=p.totalY;wasCapture=true;state=2;
        return {float(std::clamp<int64_t>(dx,-2000,2000)),float(std::clamp<int64_t>(dy,-2000,2000)),true};
    }
};
}
