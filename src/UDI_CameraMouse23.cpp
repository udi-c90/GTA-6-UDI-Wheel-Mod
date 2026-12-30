// Raw mouse movement receiver for UDI camera only, separate from the game process.
// It does not inject inputs, move cursor, register in the game process, or record buttons.
#include "MouseBridge23.h"
#include <cstdlib>
namespace {
HANDLE game=nullptr,activeEvent=nullptr,mapping=nullptr;
udimouse::Packet* shared=nullptr;
DWORD gamePid=0;
int64_t totalX=0,totalY=0;
uint64_t events=0;
bool foreground(){DWORD p=0;HWND w=GetForegroundWindow();if(w)GetWindowThreadProcessId(w,&p);return p==gamePid;}
bool capture(){return activeEvent&&WaitForSingleObject(activeEvent,0)==WAIT_OBJECT_0&&foreground();}
void publish(bool active){
    if(!shared)return;
    InterlockedIncrement(&shared->sequence);MemoryBarrier();
    shared->heartbeat=GetTickCount64();shared->totalX=totalX;shared->totalY=totalY;shared->events=events;shared->capture=active?1u:0u;shared->ready=1;
    MemoryBarrier();InterlockedIncrement(&shared->sequence);
}
LRESULT CALLBACK wnd(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_INPUT){
        const bool active=capture();
        if(active){
            RAWINPUT raw{};UINT size=sizeof raw;
            if(GetRawInputData(reinterpret_cast<HRAWINPUT>(lp),RID_INPUT,&raw,&size,sizeof(RAWINPUTHEADER))!=UINT(-1)&&raw.header.dwType==RIM_TYPEMOUSE&&!(raw.data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE)){
                const LONG dx=raw.data.mouse.lLastX,dy=raw.data.mouse.lLastY;
                if(dx||dy){totalX+=dx;totalY+=dy;++events;publish(true);}
            }
        }
        return DefWindowProcW(w,msg,wp,lp);
    }
    if(msg==WM_TIMER){
        if(WaitForSingleObject(game,0)!=WAIT_TIMEOUT){DestroyWindow(w);return 0;}
        publish(capture());return 0;
    }
    if(msg==WM_DESTROY){PostQuitMessage(0);return 0;}
    return DefWindowProcW(w,msg,wp,lp);
}
}
int wmain(int argc,wchar_t**argv){
    if(argc!=3||wcscmp(argv[1],L"--game-pid"))return 2;
    gamePid=DWORD(wcstoul(argv[2],nullptr,10));if(!gamePid)return 2;
    game=OpenProcess(SYNCHRONIZE,FALSE,gamePid);if(!game)return 3;
    wchar_t map[96],event[96];udimouse::names(gamePid,map,event);
    activeEvent=OpenEventW(SYNCHRONIZE,FALSE,event);if(!activeEvent){CloseHandle(game);return 4;}
    mapping=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(udimouse::Packet),map);
    if(!mapping||GetLastError()==ERROR_ALREADY_EXISTS){if(mapping)CloseHandle(mapping);CloseHandle(activeEvent);CloseHandle(game);return 5;}
    shared=static_cast<udimouse::Packet*>(MapViewOfFile(mapping,FILE_MAP_WRITE,0,0,sizeof(udimouse::Packet)));
    if(!shared){CloseHandle(mapping);CloseHandle(activeEvent);CloseHandle(game);return 6;}
    udimouse::Packet init{};init.gamePid=gamePid;init.writerPid=GetCurrentProcessId();std::memcpy(shared,&init,sizeof init);
    const wchar_t* cls=L"UDI_CameraMouse23_Sink";
    WNDCLASSW wc{};wc.lpfnWndProc=wnd;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=cls;
    int result=0;
    if(!RegisterClassW(&wc))result=7;
    else{
        HWND w=CreateWindowExW(0,cls,L"",0,0,0,0,0,HWND_MESSAGE,nullptr,wc.hInstance,nullptr);
        if(!w)result=8;
        else{
            RAWINPUTDEVICE dev{0x01,0x02,RIDEV_INPUTSINK,w};
            if(!RegisterRawInputDevices(&dev,1,sizeof dev))result=9;
            else{
                publish(capture());SetTimer(w,1,25,nullptr);
                MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
            }
            if(IsWindow(w))DestroyWindow(w);
        }
    }
    UnmapViewOfFile(shared);CloseHandle(mapping);CloseHandle(activeEvent);CloseHandle(game);return result;
}
