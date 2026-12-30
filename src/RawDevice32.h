#pragma once
struct Obj{GUID guid; DWORD type,offset;};
bool button(const Obj& o){return (DIDFT_GETTYPE(o.type)&DIDFT_BUTTON)!=0;}
bool axis(const Obj& o){return (DIDFT_GETTYPE(o.type)&DIDFT_AXIS)!=0;}
struct Device{
    IDirectInputDevice8W* d=nullptr;
    std::vector<Obj> objects;
    std::vector<DIOBJECTDATAFORMAT> formats;
    std::vector<unsigned char> data;
    void close(){if(d){d->Unacquire();d->Release();d=nullptr;}objects.clear();formats.clear();data.clear();}
    static BOOL CALLBACK collect(const DIDEVICEOBJECTINSTANCEW* x,void* context){
        auto* self=static_cast<Device*>(context);
        DWORD k=DIDFT_GETTYPE(x->dwType);
        if(k&DIDFT_AXIS||k&DIDFT_BUTTON||k==DIDFT_POV)
            self->objects.push_back({x->guidType,x->dwType&0x00ffffff,0});
        return DIENUM_CONTINUE;
    }
    bool open(IDirectInput8W* di,const GUID& g,HWND wnd){
        close();HRESULT hr=di->CreateDevice(g,&d,nullptr);
        if(FAILED(hr)){util::log("UDI DI CreateDevice failed 0x%08lX",(unsigned long)hr);return false;}
        hr=d->EnumObjects(&collect,this,DIDFT_ALL);
        if(FAILED(hr)||objects.empty()||objects.size()>256){util::log("UDI DI EnumObjects failed 0x%08lX objects=%zu",(unsigned long)hr,objects.size());close();return false;}
        std::stable_sort(objects.begin(),objects.end(),[](auto& a,auto& b){return !button(a)&&button(b);});
        DWORD offset=0;formats.reserve(objects.size());
        for(auto& o:objects){o.offset=offset;formats.push_back({&o.guid,offset,o.type,0});offset+=button(o)?1:4;}
        data.resize((offset+3)&~3u);
        DIDATAFORMAT fmt{sizeof(DIDATAFORMAT),sizeof(DIOBJECTDATAFORMAT),DIDF_ABSAXIS,DWORD(data.size()),DWORD(formats.size()),formats.data()};
        hr=d->SetDataFormat(&fmt);
        if(FAILED(hr)){util::log("UDI DI SetDataFormat failed 0x%08lX, objects=%zu, bytes=%zu",(unsigned long)hr,objects.size(),data.size());close();return false;}
        hr=d->SetCooperativeLevel(wnd,DISCL_NONEXCLUSIVE|DISCL_BACKGROUND);
        if(FAILED(hr)){util::log("UDI DI SetCooperativeLevel failed 0x%08lX, hwnd=%p",(unsigned long)hr,(void*)wnd);close();return false;}
        hr=d->Acquire();
        util::log("UDI DI opened: %zu objects, acquire=0x%08lX",objects.size(),(unsigned long)hr);
        return true;
    }
    bool poll(){
        if(!d)return false;d->Poll();HRESULT h=d->GetDeviceState(DWORD(data.size()),data.data());
        if(FAILED(h)){d->Acquire();d->Poll();h=d->GetDeviceState(DWORD(data.size()),data.data());}
        if(FAILED(h))util::log("UDI DI GetDeviceState failed 0x%08lX",(unsigned long)h);
        return SUCCEEDED(h);
    }
    bool getAxis(const GUID& g,long& v) const {
        for(const auto& o:objects)if(axis(o)&&IsEqualGUID(o.guid,g)){LONG a=0;memcpy(&a,data.data()+o.offset,4);v=a;return a>=0&&a<=65535;}
        return false;
    }
    bool getAxisId(int id,const GUID& fallback,long& v)const{
        if(id==-2){v=65535;return true;}
        if(id<0)return getAxis(fallback,v);
        for(const auto& o:objects)if(axis(o)&&int(DIDFT_GETINSTANCE(o.type))==id){LONG a=0;memcpy(&a,data.data()+o.offset,4);v=a;return a>=0&&a<=65535;}
        return false;
    }
    bool getButton(int index,bool& held) const {
        for(const auto& o:objects)if(button(o)&&int(DIDFT_GETINSTANCE(o.type))==index){held=(data[o.offset]&0x80)!=0;return true;}
        return false;
    }
};

