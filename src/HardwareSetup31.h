#pragma once
// Included after Hardware; console-only, never generates motor torque.
#include <cstdlib>
#include <climits>
struct SetupMutex31 {HANDLE h=nullptr;~SetupMutex31(){if(h){ReleaseMutex(h);CloseHandle(h);}}};
static BOOL CALLBACK setupEnum31(const DIDEVICEINSTANCEW* v,void* context){static_cast<std::vector<DIDEVICEINSTANCEW>*>(context)->push_back(*v);return DIENUM_CONTINUE;}
bool prompt31(const char* msg,char (&line)[128]){
    printf("%s",msg);fflush(stdout);
    if(!fgets(line,sizeof line,stdin))return false;
    line[strcspn(line,"\r\n")]=0;return true;
}
int number31(const char* msg,int lo,int hi){
    for(;;){char x[128]{};if(!prompt31(msg,x))return INT_MIN;char* end=nullptr;long n=strtol(x,&end,10);if(end!=x&&*end==0&&n>=lo&&n<=hi)return int(n);puts("Invalid selection. Try again.");}
}
void printAxis31(Device& d){
    if(!d.poll()){puts("Cannot read device.");return;}
    for(auto& o:d.objects)if(axis(o)){long v=0;int id=DIDFT_GETINSTANCE(o.type);if(d.getAxisId(id,GUID_XAxis,v))printf("  Axis %d = %ld\n",id,v);}
}
int axis31(Device& d,const char* label,bool optional=false){
    for(;;){printf("\n%s: move that control to identify its axis.\n",label);printAxis31(d);
        char x[128]{};if(!prompt31(optional?"Axis ID (-2 for none, r = refresh): ":"Axis ID (r = refresh): ",x))return INT_MIN;
        if(!strcmp(x,"r")||!strcmp(x,"R"))continue;char* end=nullptr;long n=strtol(x,&end,10);long v=0;
        if(end!=x&&!*end&&((optional&&n==-2)||(n>=0&&n<=65535&&d.getAxisId(int(n),GUID_XAxis,v))))return int(n);
        puts("Unknown axis. Try again.");
    }
}
bool capture31(Device& d,int n,const char* label,int& v){
    char x[128]{};printf("%s and hold it. ",label);if(!prompt31("Press Enter: ",x))return false;long q=0;
    if(!d.poll()||!d.getAxisId(n,GUID_XAxis,q))return false;v=int(q);printf("  Captured %d\n",v);return true;
}
bool writeNumber31(const wchar_t* file,const wchar_t* section,const wchar_t* key,int value){wchar_t x[32];swprintf_s(x,L"%d",value);return WritePrivateProfileStringW(section,key,x,file)!=FALSE;}
int setupHardware31(){
    SetConsoleTitleW(L"GTA 6 UDI Wheel Mod - Hardware Setup");SetConsoleOutputCP(CP_UTF8);
    puts("GTA 6 UDI Wheel Mod - Hardware Setup / Configurare hardware");
    puts("Close the game first. Keep the wheel and pedals connected. No force feedback is activated.");
    SetupMutex31 guard;guard.h=CreateMutexW(nullptr,TRUE,udiraw::mutexName);if(!guard.h||GetLastError()==ERROR_ALREADY_EXISTS){if(guard.h){CloseHandle(guard.h);guard.h=nullptr;}puts("WheelReader is already running. Close the game.");return 3;}
    IDirectInput8W* di=nullptr;if(FAILED(DirectInput8Create(GetModuleHandleW(nullptr),DIRECTINPUT_VERSION,IID_IDirectInput8W,reinterpret_cast<void**>(&di),nullptr)))return 4;
    std::vector<DIDEVICEINSTANCEW> list;di->EnumDevices(DI8DEVCLASS_GAMECTRL,setupEnum31,&list,DIEDFL_ATTACHEDONLY);di->Release();
    if(list.empty()){puts("No DirectInput controllers detected.");return 5;}
    for(size_t j=0;j<list.size();++j){char name[512]{};WideCharToMultiByte(CP_UTF8,0,list[j].tszProductName,-1,name,sizeof name,nullptr,nullptr);printf(" %zu. %s\n",j+1,name);}
    int w=number31("Wheel device number / Volan: ",1,int(list.size()));if(w==INT_MIN)return 6;
    int pd=number31("Pedals device number (0 = wheel) / Pedale: ",0,int(list.size()));if(pd==INT_MIN)return 6;
    int sh=number31("H-shifter device number (0 = none) / Schimbator: ",0,int(list.size()));if(sh==INT_MIN)return 6;
    wheelGuid=list[w-1].guidInstance;pedalGuid=pd?list[pd-1].guidInstance:wheelGuid;noShifter=sh==0;shiftGuid=sh?list[sh-1].guidInstance:GUID_NULL;
    Hardware h;if(!h.open()){puts("Cannot open selected devices.");return 7;}
    auto& p=h.pedalDevice();
    wheelAxis=axis31(h.wheel,"STEERING / DIRECTIE");gasAxis=axis31(p,"ACCELERATOR / ACCELERATIE");brakeAxis=axis31(p,"BRAKE / FRANA");clutchAxis=axis31(p,"CLUTCH / AMBREIAJ",true);
    if(wheelAxis==INT_MIN||gasAxis==INT_MIN||brakeAxis==INT_MIN||clutchAxis==INT_MIN||(gasAxis==brakeAxis)||(clutchAxis>=0&&(clutchAxis==gasAxis||clutchAxis==brakeAxis))||(!separatePedals()&&(wheelAxis==gasAxis||wheelAxis==brakeAxis||wheelAxis==clutchAxis))){h.close();puts("Invalid or duplicate axes; try again.");return 8;}
    int l=0,c=0,r=0,gr=0,gf=0,br=0,bf=0,cr=65535,cf=0;
    bool ok=capture31(h.wheel,wheelAxis,"Turn wheel full LEFT",l)&&capture31(h.wheel,wheelAxis,"Center wheel",c)&&capture31(h.wheel,wheelAxis,"Turn wheel full RIGHT",r)&&capture31(p,gasAxis,"Release accelerator",gr)&&capture31(p,gasAxis,"Press accelerator fully",gf)&&capture31(p,brakeAxis,"Release brake",br)&&capture31(p,brakeAxis,"Press brake fully",bf);
    if(clutchAxis!=-2)ok=ok&&capture31(p,clutchAxis,"Release clutch",cr)&&capture31(p,clutchAxis,"Press clutch fully",cf);
    if(!ok||std::min(l,r)+1000>=c||c+1000>=std::max(l,r)||abs(gr-gf)<=1000||abs(br-bf)<=1000||abs(cr-cf)<=1000){h.close();puts("Calibration failed; verify full travel and axis selections.");return 9;}
    for(int& v:buttons)v=-1;
    if(!noShifter){
        auto& sd=h.shiftDevice();
        puts("For each gear, put lever in that gear and hold; Enter to capture; type s and Enter to skip.");
        for(int k=0;k<8;++k){char label[64],x[128]{};if(k==7)strcpy_s(label,"Reverse: ");else sprintf_s(label,"Gear %d: ",k+1);
            if(!prompt31(label,x)){h.close();return 10;}if(!strcmp(x,"s")||!strcmp(x,"S"))continue;
            if(!sd.poll()){h.close();return 10;}int id=-1,count=0;
            for(auto& o:sd.objects)if(button(o)){int index=DIDFT_GETINSTANCE(o.type);bool held=false;if(index<128&&sd.getButton(index,held)&&held){id=index;++count;}}
            bool duplicate=false;for(int j=0;j<k;j++)if(buttons[j]==id&&id>=0)duplicate=true;
            if(count==1&&!duplicate){buttons[k]=id;printf("  Button %d\n",id);}else{puts("  No unique button detected; gear not mapped. You can rerun setup.");}
        }
    }
    h.close();
    char confirm[128]{};if(!prompt31("Save setup? Type y and Enter: ",confirm)||(_stricmp(confirm,"y")&&_stricmp(confirm,"yes"))){puts("Cancelled; settings unchanged.");return 11;}
    wchar_t tmpHardware[1200]{},tmpTuning[1200]{};
    swprintf_s(tmpHardware,L"%ls.setup.tmp",ini);swprintf_s(tmpTuning,L"%ls.setup.tmp",udipath31::tuning);
    DeleteFileW(tmpHardware);DeleteFileW(tmpTuning);
    if(GetFileAttributesW(ini)!=INVALID_FILE_ATTRIBUTES&&!CopyFileW(ini,tmpHardware,TRUE))return 12;
    if(GetFileAttributesW(udipath31::tuning)!=INVALID_FILE_ATTRIBUTES&&!CopyFileW(udipath31::tuning,tmpTuning,TRUE))return 12;
    auto guid=[&](const wchar_t* key,const GUID& g,const wchar_t* alias=nullptr){wchar_t x[64]{};return WritePrivateProfileStringW(L"devices",key,alias?alias:(StringFromGUID2(g,x,_countof(x))?x:L""),tmpHardware)!=FALSE;};
    ok=guid(L"wheel_guid",wheelGuid)&&guid(L"pedal_guid",pedalGuid,separatePedals()?nullptr:L"wheel")&&guid(L"shifter_guid",shiftGuid,noShifter?L"none":nullptr);
    // New hardware is not pre-confirmed for special motor switch reports.
    ok=WritePrivateProfileStringW(L"devices",L"ffb_verified_guid",L"",tmpHardware)&&ok;
    const wchar_t* axisKeys[]={L"wheel",L"gas",L"brake",L"clutch"};int axisVals[]={wheelAxis,gasAxis,brakeAxis,clutchAxis};
    for(int i=0;i<4;i++)ok=writeNumber31(tmpHardware,L"axes",axisKeys[i],axisVals[i])&&ok;
    for(int k=0;k<8;k++){wchar_t key[20];if(k==7)wcscpy_s(key,L"reverse");else swprintf_s(key,L"gear%d",k+1);ok=writeNumber31(tmpHardware,L"shifter",key,buttons[k])&&ok;}
    const wchar_t* keys[]={L"wheel_left",L"wheel_center",L"wheel_right",L"wheel_invert",L"gas_rest",L"gas_full",L"brake_rest",L"brake_full",L"clutch_rest",L"clutch_full"};
    const int vals[]={std::min(l,r),c,std::max(l,r),l>r,gr,gf,br,bf,cr,cf};
    for(int i=0;i<10;i++)ok=writeNumber31(tmpTuning,L"tuning",keys[i],vals[i])&&ok;
    WritePrivateProfileStringW(nullptr,nullptr,nullptr,tmpHardware);WritePrivateProfileStringW(nullptr,nullptr,nullptr,tmpTuning);
    if(ok)ok=MoveFileExW(tmpTuning,udipath31::tuning,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE&&MoveFileExW(tmpHardware,ini,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
    if(!ok){DeleteFileW(tmpHardware);DeleteFileW(tmpTuning);puts("Could not save both configuration files. Rerun setup in a writable folder.");return 12;}
    puts("Setup saved. Start the game normally; Ctrl+U opens the mod menu.");
    char end[128]{};prompt31("Press Enter to exit. ",end);return 0;
}
