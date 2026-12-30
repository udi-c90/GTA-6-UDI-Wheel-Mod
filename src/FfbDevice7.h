#include "Continuity30.h"
#pragma once
#include "FfbProtocol7.h"
#include "FfbGate33.h"
// Included after Hardware; same DirectInput device as the raw axis reader.
struct ForceMotor {
    IDirectInputDevice8W* dev=nullptr; IDirectInputEffect* effect=nullptr; HWND wnd=nullptr;
    HANDLE file=INVALID_HANDLE_VALUE,statusFile=INVALID_HANDLE_VALUE;
    uint64_t statusSeq=0,statusAt=0,statusRetry=0;bool clipWindow=false;
    DWORD xOffset=0,originalCenter=0;
    bool paused=false;DWORD gameOwner=0;bool needsConfirmation33=false;DWORD gateFlags33=0,gateGain33=0;uint64_t gateLast33=0;
    bool centerKnown=false,switched=false,blocked=false,actuatorsChanged=false,dynamic=true;
    uint64_t retry=0,lastUpdate=0,lastLog=0,born=0,lastStart=0;
    uint32_t mode=0;
    float lastRaw=0,velocity=0,output=0,acceleration=0,filteredTarget=0;
    static constexpr DWORD durationUs=150000;
    static constexpr DWORD unsafeFlags=DIGFFS_PAUSED|DIGFFS_POWEROFF|DIGFFS_SAFETYSWITCHOFF|DIGFFS_DEVICELOST;
    void stop(const char* reason){
        if(effect){HRESULT hr=effect->Stop();effect->Unload();effect->Release();effect=nullptr;util::log("FFB effect stop hr=0x%08lX",(unsigned long)hr);}
        if(dev&&switched){
            if(actuatorsChanged)dev->SendForceFeedbackCommand(DISFFC_SETACTUATORSOFF);
            dev->Unacquire();
            if(centerKnown){DIPROPDWORD ac{};ac.diph={sizeof ac,sizeof(DIPROPHEADER),0,DIPH_DEVICE};ac.dwData=originalCenter;
                HRESULT hr=dev->SetProperty(DIPROP_AUTOCENTER,&ac.diph);if(FAILED(hr))util::log("FFB restore autocenter HRESULT=0x%08lX",(unsigned long)hr);}
            HRESULT h=dev->SetCooperativeLevel(wnd,DISCL_NONEXCLUSIVE|DISCL_BACKGROUND);
            HRESULT a=dev->Acquire();
            util::log("FFB STOP %s | restore cooperative=0x%08lX acquire=0x%08lX",reason,(unsigned long)h,(unsigned long)a);
        }
        dev=nullptr;wnd=nullptr;paused=false;gameOwner=0;centerKnown=switched=actuatorsChanged=false;lastUpdate=lastStart=0;mode=0;velocity=output=acceleration=filteredTarget=0;clipWindow=false;
    }
    bool start(Hardware& hw,bool zeroOnly=false,bool confirmed=false){
        needsConfirmation33=false;dev=hw.wheel.d;wnd=hw.hwnd;DIDEVCAPS caps{};caps.dwSize=sizeof caps;
        HRESULT hr=dev->GetCapabilities(&caps);
        if(FAILED(hr)||!(caps.dwFlags&DIDC_FORCEFEEDBACK)){util::log("FFB unavailable: no DirectInput FFB capability");stop("unsupported");return false;}
        bool found=false;for(auto& o:hw.wheel.objects)if(axis(o)&&(wheelAxis>=0?int(DIDFT_GETINSTANCE(o.type))==wheelAxis:IsEqualGUID(o.guid,GUID_XAxis))){xOffset=o.offset;found=true;break;}
        if(!found){stop("steering force axis missing");return false;}
        DIPROPDWORD ac{};ac.diph={sizeof ac,sizeof(DIPROPHEADER),0,DIPH_DEVICE};
        hr=dev->GetProperty(DIPROP_AUTOCENTER,&ac.diph);
        if(FAILED(hr)){util::log("FFB cannot read autocenter property 0x%08lX",(unsigned long)hr);stop("autocenter unknown");return false;}
        centerKnown=true;originalCenter=ac.dwData;
        dev->Unacquire();switched=true;
        hr=dev->SetCooperativeLevel(wnd,DISCL_EXCLUSIVE|DISCL_BACKGROUND);
        if(SUCCEEDED(hr)){ac.dwData=DIPROPAUTOCENTER_OFF;hr=dev->SetProperty(DIPROP_AUTOCENTER,&ac.diph);}
        if(SUCCEEDED(hr))hr=dev->Acquire();
        if(FAILED(hr)){util::log("FFB acquire failed HRESULT=0x%08lX",(unsigned long)hr);stop("exclusive acquire failed");return false;}
        DWORD flags=0;HRESULT stateHr=dev->GetForceFeedbackState(&flags);
        DIPROPDWORD gain{};gain.diph={sizeof gain,sizeof(DIPROPHEADER),0,DIPH_DEVICE};
        HRESULT gainHr=dev->GetProperty(DIPROP_FFGAIN,&gain.diph);
        DIEFFECTINFOW info{};info.dwSize=sizeof info;HRESULT infoHr=dev->GetEffectInfo(&info,GUID_ConstantForce);
        dynamic=FAILED(infoHr)||(info.dwDynamicParams&DIEP_TYPESPECIFICPARAMS)!=0;
        util::log("FFB device state hr=0x%08lX flags=0x%08lX gain_hr=0x%08lX gain=%lu effect_info_hr=0x%08lX dynamic=0x%08lX",
            (unsigned long)stateHr,(unsigned long)flags,(unsigned long)gainHr,(unsigned long)gain.dwData,(unsigned long)infoHr,(unsigned long)info.dwDynamicParams);
        if((SUCCEEDED(stateHr)&&(flags&unsafeFlags))||(SUCCEEDED(gainHr)&&gain.dwData==0)){
            stop("driver reports disabled safety/power/zero gain");return false;
        }
        if(SUCCEEDED(stateHr)&&(flags&DIGFFS_USERFFSWITCHOFF)){
            util::log("FFB USERFFSWITCHOFF reported; verified saved device=%d zero=%d actuators_on=%d",confirmed,zeroOnly,(flags&DIGFFS_ACTUATORSON)!=0);
            // Do not change the reported switch. A user-held low-force test is allowed
            // only if the actuator is explicitly ON; normal force needs session confirmation.
            if(!zeroOnly&&(!confirmed||!verifiedWheel||!ffbgate33::contradictory(flags,stateHr,gainHr,gain.dwData))){needsConfirmation33=ffbgate33::contradictory(flags,stateHr,gainHr,gain.dwData);gateFlags33=flags;gateGain33=gain.dwData;stop("USERFFSWITCHOFF - check driver switch / saved wheel identity");return false;}
        }
        if(!zeroOnly&&SUCCEEDED(stateHr)&&(flags&DIGFFS_ACTUATORSOFF)){
            hr=dev->SendForceFeedbackCommand(DISFFC_SETACTUATORSON);
            util::log("FFB actuator enable hr=0x%08lX",(unsigned long)hr);
            if(FAILED(hr)){stop("actuator enable refused");return false;}
            actuatorsChanged=true;
        }
        DICONSTANTFORCE c{0};LONG dir=DI_FFNOMINALMAX;DIEFFECT e{};
        e.dwSize=sizeof e;e.dwFlags=DIEFF_CARTESIAN|DIEFF_OBJECTOFFSETS;e.dwDuration=durationUs;
        e.dwGain=DI_FFNOMINALMAX;e.dwTriggerButton=DIEB_NOTRIGGER;e.cAxes=1;e.rgdwAxes=&xOffset;e.rglDirection=&dir;
        e.cbTypeSpecificParams=sizeof c;e.lpvTypeSpecificParams=&c;
        hr=dev->CreateEffect(GUID_ConstantForce,&e,&effect,nullptr);
        if(FAILED(hr)||!effect){util::log("FFB initialization failed HRESULT=0x%08lX",(unsigned long)hr);stop("initialization error");return false;}
        HRESULT dl=effect->Download();
        if(FAILED(dl)){util::log("FFB download failed HRESULT=0x%08lX",(unsigned long)dl);stop("effect download refused");return false;}
        util::log("FFB READY (alpha30 explicit Start, finite 150ms, max 100%% selectable, dynamic=%d)",dynamic);
        return true;
    }
    void suspend(const char* reason){
        if(!effect||paused)return;
        HRESULT h=effect->Stop();
        if(FAILED(h)){stop("effect stop refused");blocked=true;return;}
        paused=true;lastStart=0;velocity=acceleration=output=filteredTarget=0;clipWindow=false;
        util::log("FFB torque suspended without releasing input: %s",reason);
    }
    void gateNotice33(const ffb::Packet& p,uint64_t now){if(!needsConfirmation33||now-gateLast33<200)return;gateLast33=now;ffbgate33::Notice n{};n.game=p.gamePid;n.reader=p.readerPid;n.tick=now;n.wheel=wheelGuid;n.flags=gateFlags33;n.gain=gateGain33;ffbgate33::publish(n);}
    void tick(Hardware& hw,bool ready,uint32_t raw,uint64_t now){
        if(file==INVALID_HANDLE_VALUE&&now>=retry){file=ffb::open(false);retry=now+350;}
        ffb::Packet p{};DWORD fg=0;HWND w=GetForegroundWindow();if(w)GetWindowThreadProcessId(w,&fg);
        bool readOK=ready&&file!=INVALID_HANDLE_VALUE&&ffb::read(file,p);
        now=GetTickCount64();
        bool ownerOK=readOK&&p.gamePid&&p.readerPid==GetCurrentProcessId()&&fg==p.gamePid;
        if(!ready||!fg||(dev&&fg!=gameOwner)){if(dev)stop("focus or hardware lost");blocked=false;needsConfirmation33=false;return;}
        if(!ownerOK){
            if(dev&&fg==gameOwner)suspend("temporary command unavailable");
            return;
        }
        if(!p.active){if(dev)suspend("game FFB disarmed");blocked=false;needsConfirmation33=false;return;}
        if(!ffb::fresh(p,now,GetCurrentProcessId())){if(dev)suspend("stale force command");return;}
        if(blocked){gateNotice33(p,now);return;}
        if(!effect){if(!start(hw,false,p.reserved==1&&refreshVerifiedWheel())){blocked=true;gateNotice33(p,now);return;}gameOwner=p.gamePid;lastRaw=float(raw);lastUpdate=born=GetTickCount64();mode=p.active;return;}
        if(now-lastUpdate<10&&!paused)return;
        float dt=float(now-lastUpdate)/1000.f;
        if(udi30::restartEffect(lastUpdate,now,paused)){
            // The input device remains acquired. The hardware watchdog limits
            // old torque; with a fresh packet restart from zero with the usual slew.
            util::log("FFB fresh resume without re-acquiring wheel (gap=%llu ms)",(unsigned long long)(now-lastUpdate));
            paused=false;lastRaw=float(raw);velocity=acceleration=output=filteredTarget=0;lastStart=0;dt=.010f;
        }
        float rate=(float(raw)-lastRaw)/32768.f/dt;
        float priorVelocity=velocity;
        velocity+=(std::clamp(rate,-8.f,8.f)-velocity)*std::min(dt*18.f,1.f);
        acceleration+=(std::clamp((velocity-priorVelocity)/dt,-35.f,35.f)-acceleration)*std::min(dt*18.f,1.f);
        lastRaw=float(raw);lastUpdate=now;
        auto mixed=ffb::mixDetailed(p,velocity,acceleration,float((now-born)%100000)/1000.f);
        float rawTarget=mixed.output;
        float alpha=p.simulation&&p.smoothingMs>0.f?1.f-std::exp(-dt/(p.smoothingMs*.001f)):1.f;
        filteredTarget+=(rawTarget-filteredTarget)*alpha;
        float target=filteredTarget;
        float step=dt*p.slewRate;
        output=std::clamp(target,output-step,output+step);
        float hard=std::min(ffb::cap,p.master*p.motorLimit);
        output=std::clamp(output,-hard,hard);
        DICONSTANTFORCE c{LONG(std::lround(output*DI_FFNOMINALMAX))};
        DIEFFECT e{};e.dwSize=sizeof e;e.cbTypeSpecificParams=sizeof c;e.lpvTypeSpecificParams=&c;
        HRESULT update=effect->SetParameters(&e,DIEP_TYPESPECIFICPARAMS|(dynamic?DIEP_NORESTART:0));
        if(FAILED(update)&&dynamic){
            util::log("FFB no-restart update refused 0x%08lX; fallback dynamic flag off",(unsigned long)update);
            dynamic=false;update=effect->SetParameters(&e,DIEP_TYPESPECIFICPARAMS);
        }
        if(FAILED(update)){util::log("FFB update failed 0x%08lX",(unsigned long)update);stop("device command refused");blocked=true;return;}
        // Finite playback, refresh before expiry rather than restarting on every update.
        HRESULT startHr=S_OK; bool restarted=false;
        if(!lastStart||now-lastStart>=50){startHr=effect->Start(1,0);lastStart=now;restarted=true;}
        if(FAILED(startHr)){util::log("FFB Start failed 0x%08lX",(unsigned long)startHr);stop("Start refused");blocked=true;return;}
        clipWindow=clipWindow||mixed.clipping;
        if(now-statusAt>=50){
            statusAt=now;
            if(statusFile==INVALID_HANDLE_VALUE&&now>=statusRetry){statusFile=ffb::openStatus(true);statusRetry=now+350;}
            if(statusFile!=INVALID_HANDLE_VALUE){
                ffb::MotorStatus report{};report.gamePid=p.gamePid;report.readerPid=p.readerPid;report.tick=now;report.seq=++statusSeq;
                report.output=output;report.target=target;report.limit=hard;report.clipping=clipWindow?1:0;
                if(!ffb::writeStatus(statusFile,report)){CloseHandle(statusFile);statusFile=INVALID_HANDLE_VALUE;}
            }
            clipWindow=false;
        }
        if(now-lastLog>=100||restarted&&mode==2){
            lastLog=now;DWORD effectState=0,deviceState=0;
            HRESULT effectHr=effect->GetEffectStatus(&effectState),devHr=dev->GetForceFeedbackState(&deviceState);
            int playing=SUCCEEDED(effectHr)?((effectState&DIEGES_PLAYING)?1:0):-1;
            util::log("FFB alpha14 mode=%u out=%+.4f target=%+.4f raw_target=%+.4f primary=%+.4f detail=%+.4f clip=%d sim=%u sat=%+.4f counter=%+.4f relief=%.3f vel=%+.4f damp=%.3f park=%.3f road=%+.4f slip=%.3f impact=%.3f engine=%.3f brake=%.3f curb=%.3f abs_proxy=%.3f friction=%.3f inertia=%.3f smooth_ms=%.1f gamma=%.2f master=%.2f min=%.3f limit=%.2f update_hr=0x%08lX start_hr=0x%08lX effect_hr=0x%08lX effect_flags=0x%08lX playing=%d device_hr=0x%08lX device_flags=0x%08lX raw=%u",
                mode,output,target,rawTarget,mixed.primary,mixed.detail,mixed.clipping,p.simulation,p.sat,p.counter,p.counterRelief,velocity,p.damp,p.park,p.road,p.slip,p.impact,p.engine,p.brake,p.curbs,p.absVib,p.friction,p.inertia,p.smoothingMs,p.responseGamma,p.master,p.minForce,p.motorLimit,
                (unsigned long)update,(unsigned long)startHr,(unsigned long)effectHr,(unsigned long)effectState,playing,(unsigned long)devHr,(unsigned long)deviceState,raw);
            if(SUCCEEDED(devHr)&&((deviceState&(unsafeFlags|DIGFFS_ACTUATORSOFF))||((deviceState&DIGFFS_USERFFSWITCHOFF)&&(!(deviceState&DIGFFS_ACTUATORSON)||!p.reserved||!verifiedWheel)))){stop("driver now reports power/actuator disabled");blocked=true;return;}
        }
    }
    bool zeroProbe(Hardware& hw){
        if(!start(hw,true))return false;
        HRESULT h=effect->Start(1,0);
        Sleep(25);
        DWORD es=0,ds=0;HRESULT eh=effect->GetEffectStatus(&es),dh=dev->GetForceFeedbackState(&ds);
        util::log("FFB ZERO PROBE start_hr=0x%08lX effect_hr=0x%08lX effect_flags=0x%08lX playing=%d device_hr=0x%08lX device_flags=0x%08lX force=0",
            (unsigned long)h,(unsigned long)eh,(unsigned long)es,SUCCEEDED(eh)?((es&DIEGES_PLAYING)?1:0):-1,(unsigned long)dh,(unsigned long)ds);
        bool ok=SUCCEEDED(h)&&SUCCEEDED(eh)&&(es&DIEGES_PLAYING)&&(!SUCCEEDED(dh)||!(ds&(unsafeFlags|DIGFFS_ACTUATORSOFF|DIGFFS_USERFFSWITCHOFF)));
        stop("zero probe complete");return ok;
    }
    void close(){stop("reader exit");if(file!=INVALID_HANDLE_VALUE){CloseHandle(file);file=INVALID_HANDLE_VALUE;}if(statusFile!=INVALID_HANDLE_VALUE){CloseHandle(statusFile);statusFile=INVALID_HANDLE_VALUE;}}
};
