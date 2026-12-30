#pragma once
// Included after Hardware; wheel/shifter data is reused, not acquired twice.
#include "ButtonBridge.h"
#include "DeviceName34.h"
struct ExtraButtons {
    struct Extra{GUID id;Device device;};
    std::vector<std::unique_ptr<Extra>> extra;
    uint64_t scanAt=0,seq=0;HANDLE file=INVALID_HANDLE_VALUE;
    Hardware* hw=nullptr;
    static BOOL CALLBACK collect(const DIDEVICEINSTANCEW* v,void* context){
        auto& self=*static_cast<ExtraButtons*>(context);
        if(udibtn::equal(v->guidInstance,wheelGuid)||udibtn::equal(v->guidInstance,pedalGuid)||(!noShifter&&udibtn::equal(v->guidInstance,shiftGuid)))return DIENUM_CONTINUE;
        for(auto& d:self.extra)if(udibtn::equal(d->id,v->guidInstance))return DIENUM_CONTINUE;
        if(self.extra.size()>=udibtn::maxDevices-6)return DIENUM_STOP;
        auto d=std::make_unique<Extra>();d->id=v->guidInstance;
        if(d->device.open(self.hw->di,d->id,self.hw->hwnd)){self.extra.push_back(std::move(d));}
        return DIENUM_CONTINUE;
    }
    void closeDevices(){for(auto& d:extra)d->device.close();extra.clear();scanAt=0;hw=nullptr;}
    void add(udibtn::Packet& p,const GUID& id,Device& dev){
        if(!dev.d||p.count>=udibtn::maxDevices)return;
        auto& out=p.dev[p.count++];out.id=id;
        DIDEVICEINSTANCEW info{};info.dwSize=sizeof info;
        if(SUCCEEDED(dev.d->GetDeviceInfo(&info)))udiname34::product(info.tszProductName,out.name);
        out.name[sizeof out.name-1]=0;if(!out.name[0])strcpy_s(out.name,"DirectInput");
        for(const auto& o:dev.objects){
            if(button(o)){unsigned idx=DIDFT_GETINSTANCE(o.type);if(idx<128&&(dev.data[o.offset]&0x80))udibtn::set(out,idx);}
            else if(DIDFT_GETTYPE(o.type)==DIDFT_POV){DWORD angle=0;memcpy(&angle,dev.data.data()+o.offset,4);unsigned hat=DIDFT_GETINSTANCE(o.type);
                if(hat<4&&angle<36000){unsigned dir=((angle+4500)/9000)%4;udibtn::set(out,128+hat*4+dir);}}
        }
    }
    void addXInput(udibtn::Packet& p){
        for(DWORD j=0;j<XUSER_MAX_COUNT&&p.count<udibtn::maxDevices;j++){
            XINPUT_STATE s{};if(XInputGetState(j,&s)!=ERROR_SUCCESS)continue;
            auto& out=p.dev[p.count++];out.id={0x55444958,0x3942,0x0001,{0x58,0x49,0x4E,0x50,0x55,0x54,0,static_cast<unsigned char>(j)}};
            snprintf(out.name,sizeof out.name,"XInput slot %lu",(unsigned long)(j+1));
            const WORD flags[]={XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_RIGHT,
                XINPUT_GAMEPAD_START,XINPUT_GAMEPAD_BACK,XINPUT_GAMEPAD_LEFT_THUMB,XINPUT_GAMEPAD_RIGHT_THUMB,
                XINPUT_GAMEPAD_LEFT_SHOULDER,XINPUT_GAMEPAD_RIGHT_SHOULDER,XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_B,XINPUT_GAMEPAD_X,XINPUT_GAMEPAD_Y};
            for(unsigned k=0;k<_countof(flags);k++)if(s.Gamepad.wButtons&flags[k])udibtn::set(out,k);
        }
    }
    void tick(Hardware& h,bool ready,uint64_t now,bool allowScan){
        if(file==INVALID_HANDLE_VALUE)file=udibtn::open(true);
        if(file==INVALID_HANDLE_VALUE)return;
        udibtn::Packet p{};p.pid=GetCurrentProcessId();p.seq=++seq;p.tick=now;
        if(ready){
            hw=&h;
            if(allowScan&&now>=scanAt){
                scanAt=now+2500;
                h.di->EnumDevices(DI8DEVCLASS_GAMECTRL,&collect,this,DIEDFL_ATTACHEDONLY);
            }
            add(p,wheelGuid,h.wheel);if(separatePedals())add(p,pedalGuid,h.pedals);if(separateShifter())add(p,shiftGuid,h.shifter);
            for(auto it=extra.begin();it!=extra.end();){
                if(!(*it)->device.poll()){(*it)->device.close();it=extra.erase(it);}
                else{add(p,(*it)->id,(*it)->device);++it;}
            }
            addXInput(p);
        }
        p.tick=GetTickCount64();if(!udibtn::write(file,p)){CloseHandle(file);file=INVALID_HANDLE_VALUE;}
    }
    void close(){closeDevices();if(file!=INVALID_HANDLE_VALUE){CloseHandle(file);file=INVALID_HANDLE_VALUE;}}
};
