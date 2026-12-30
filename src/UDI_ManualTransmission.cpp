// GTA 6 UDI Wheel Mod - independent ViceHook plugin, v0.9.1.
// Offline-only test: native per-frame analog actions; no virtual controller or key injection.
#define NOMINMAX
#include <windows.h>
#include "Paths31.h"
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <atomic>
#include <share.h>
#include "main.h"
#include "natives.h"
#include "WheelBridge.h"
#include "WheelCurves.h"
#include "DirectSteering.h"
#include "ExclusiveSteering.h"
#include "FfbModel7.h"
#include "TransmissionBackend.h"
#include "ButtonMapper.h"
#include "CabCamera23.h"
#include "NativeLook25.h"
#include "MouseBridge23.h"
#include "LiveTuning16.h"
#include "RealisticHandling17.h"
#include "StraightLine18.h"
#include "RoadDetail19.h"
#include "Ui26.h"
#include "RevAudio27.h"
#include "AdaptiveDrive091.h"
#include "NativeClutch091.h"
#include "VehicleKinds29.h"
#include "VehicleSurface30.h"
#include "Continuity30.h"
#include "Persistence28.h"
#include "AutoStart31.h"
#include "InGameSetup32.h"
#include "DeviceName34.h"
#include "FfbGate33.h"

namespace {
constexpr const wchar_t* tunePath=udipath31::tuning;
constexpr uint32_t build=1794606036u;
constexpr uint32_t white=0xF5F5F5FF, muted=0xC5C5C5FF, accent=0xFFCC05FF, warn=0xFFD866FF;
constexpr uint32_t joaat(const char* x){
    uint32_t h=0;while(*x){unsigned c=static_cast<unsigned char>(*x++);if(c>='A'&&c<='Z')c+='a'-'A';h+=c;h+=h<<10;h^=h>>6;}
    h+=h<<3;h^=h>>11;h+=h<<15;return h;
}
constexpr auto steerAction=joaat("INPUT_VEH_MOVE_LR"),gasAction=joaat("INPUT_VEH_ACCELERATE"),brakeAction=joaat("INPUT_VEH_BRAKE");
constexpr auto boatGasAction=joaat("INPUT_VEH_BOAT_ACCELERATE"),boatBrakeAction=joaat("INPUT_VEH_BOAT_BRAKE"),boatSteerAction=joaat("INPUT_VEH_BOAT_TURN_LR");
struct Setting{const char* label;const wchar_t* key;int value,lo,hi,step;};
enum {Left,Center,Right,Dead,Anti,Gamma,Gain,Invert,GasRest,GasFull,GasDead,GasGamma,BrakeRest,BrakeFull,BrakeDead,BrakeGamma,ClutchRest,ClutchFull,ClutchDead,ClutchGamma,ClutchThreshold,Hud,PhysicalDegrees,EffectiveDegrees,DirectMode,ExclusiveMode,Continuity,FfbEnable,FfbMaster,FfbSAT,FfbDampLow,FfbDampHigh,FfbRoad,FfbSlip,FfbImpact,FfbEngine,FfbBrake,FfbInvert,FfbMin,FfbPark,FfbVerified,FfbMotorLimit,TransMode,TransWrites,AutoDSlot,AutoRSlot,AutoSSlot,ClutchBite,StallEnable,AutoSwitch,FfbMultiplier,AutoNSlot,SportBias,CoastAssist,FfbDampMid,FfbSatLow,FfbSatMid,FfbSatHigh,FfbProgress,FfbUnder,FfbOver,FfbPeak,FfbDriftRelief,FfbSim,FfbTyre,FfbCaster,FfbAssist,FfbWheelbase,FfbDyn,FfbStatic,FfbMinDamp,FfbSpeedSens,FfbFriction,FfbInertia,FfbSmooth,FfbResponse,FfbFx,FfbSlew,FfbCurbs,FfbAbs,FfbSimMin,FfbSoftLock,SteerFilter,CabEnable,CabHeight,CabDistance,VisualDiag,SpeedCenterGain,SpeedStart,SpeedFull,FfbFallbackLock,FfbCenterStability,FfbCenterWindow,FfbCenterDamp,AutoPSlot,HandlingEnable,HandlingBrake,HandlingBias,HandlingLock,HandlingGrip,HandlingTraction,HandlingLowSpeed,HandlingEbd,StraightEnable,StraightStrength,StraightCap,RoadEnhanced,RoadBumpGain,RoadTextureGain,CabFovEnable,CabFov,CabTilt,CabHide,HeadEnable,HeadRotation,HeadTranslation,HeadSmoothing,HeadInvertYaw,HeadInvertPitch,HeadInvertRoll,HeadInvertX,HeadInvertY,HeadInvertZ,CabAuto,CabPositionMode,HeadScope,MouseEnable,MouseGain,MouseReturnDelay,MouseInvertY,NativeHeadSmooth,NativeHeadResponse,NativeHeadPrediction,HudMode,HudGear,HudSpeed,HudRpm,HudFfb,HudStatus,HudX,HudY,HudScale,HudOpacity,RevAudio,MotoDegrees,BoatDegrees,MotoFfb,BoatFfb,AutoEngineStart,AutoMSlot,DriftAdaptive,DriftFallbackDeg,DriftGuardGain,ClutchWidth,ClutchCouplingCurve,ClutchTorqueAssist,Count};
Setting s[Count]={
    {"Steering left",L"wheel_left",0,0,65535,1},
    {"Steering center",L"wheel_center",32768,0,65535,1},
    {"Steering right",L"wheel_right",65535,0,65535,1},
    {"Steering deadzone (%)",L"wheel_dead_tenths",2,0,300,1},
    {"Steering anti-deadzone (%)",L"wheel_anti",0,0,50,1},
    {"Steering response (%)",L"wheel_gamma",100,25,300,5},
    {"Steering gain (%)",L"wheel_gain",100,25,200,5},
    {"Invert steering",L"wheel_invert",0,0,1,1},
    {"Accelerator released",L"gas_rest",65535,0,65535,1},
    {"Accelerator pressed",L"gas_full",0,0,65535,1},
    {"Accelerator deadzone (%)",L"gas_dead",0,0,50,1},
    {"Accelerator curve (%)",L"gas_curve",100,25,300,5},
    {"Brake released",L"brake_rest",65535,0,65535,1},
    {"Brake pressed",L"brake_full",0,0,65535,1},
    {"Brake deadzone (%)",L"brake_dead",0,0,50,1},
    {"Brake curve (%)",L"brake_curve",100,25,300,5},
    {"Clutch released",L"clutch_rest",65535,0,65535,1},
    {"Clutch pressed",L"clutch_full",0,0,65535,1},
    {"Clutch deadzone (%)",L"clutch_dead",0,0,50,1},
    {"Clutch curve (%)",L"clutch_curve",100,25,300,5},
    {"Clutch seen as pressed (%)",L"clutch_threshold",60,10,95,5},
    {"Driving HUD",L"hud",1,0,1,1},
    {"Driver wheel range (deg)",L"wheel_physical_degrees",900,180,1800,30},
    {"Car rotation (deg)",L"wheel_effective_degrees",900,180,1800,30},
    {"Direct vehicle steering",L"wheel_direct_vehicle",1,0,1,1},
    {"Exclusive engine steering",L"wheel_exclusive_engine",1,0,1,1},
    {"Continuity fallback (legacy)",L"wheel_continuity",0,0,1,1},
    {"Enable force feedback",L"ffb_enable",1,0,1,1},
    {"Master intensity (%)",L"ffb_master",70,0,100,5},
    {"Self-aligning torque (%)",L"ffb_sat",80,0,100,5},
    {"Damping 0 km/h (%)",L"ffb_damp_low",40,0,100,5},
    {"Damping 110+ km/h (%)",L"ffb_damp_high",60,0,100,5},
    {"Road / suspension detail (%)",L"ffb_road",25,0,100,5},
    {"Tyre slip vibration (%)",L"ffb_slip",20,0,100,5},
    {"Collision vibration (%)",L"ffb_impact",15,0,100,5},
    {"Engine vibration (%)",L"ffb_engine",0,0,100,5},
    {"Brake slip vibration (%)",L"ffb_brake",10,0,100,5},
    {"Invert motor force",L"ffb_invert",0,0,1,1},
    {"Minimum force (% motor)",L"ffb_minimum_motor",3,0,12,1},
    {"Parking resistance (%)",L"ffb_parking",25,0,100,5},
    {"Verified wheel (internal)",L"ffb_confirmed_session",0,0,1,1},
    {"Motor limit (%)",L"ffb_motor_limit",75,15,100,5},
    {"Driving mode",L"trans_mode",0,0,2,1},
    {"Direct transmission",L"trans_direct",1,0,1,1},
    {"Real auto D slot",L"trans_d_slot",2,1,7,1},
    {"Real auto R slot (-1 = R)",L"trans_r_slot",-1,-1,7,1},
    {"Real auto S slot (0 = off)",L"trans_s_slot",3,0,7,1},
    {"Clutch bite point (%)",L"clutch_bite",55,25,85,5},
    {"Manual engine stall",L"manual_stall",1,0,1,1},
    {"Auto-enable on accelerator",L"auto_switch",1,0,1,1},
    {"Force multiplier (%)",L"ffb_multiplier",150,50,300,5},
    {"Real auto N slot (0 = free)",L"trans_n_slot",0,0,7,1},
    {"Sport shift bias (%)",L"trans_sport_bias",55,0,100,5},
    {"Low-speed coast assist (%)",L"trans_coast",65,0,100,5},
    {"Damping 30 km/h (%)",L"ffb_damp_mid",50,0,100,5},
    {"Centering 0 km/h (%)",L"ffb_sat_low",85,0,150,5},
    {"Centering 30 km/h (%)",L"ffb_sat_mid",100,0,150,5},
    {"Centering 110+ km/h (%)",L"ffb_sat_high",110,0,150,5},
    {"Progressive curve (%)",L"ffb_progression",165,80,240,5},
    {"Understeer force loss (%)",L"ffb_understeer",75,0,100,5},
    {"Countersteer strength (%)",L"ffb_oversteer",65,0,100,5},
    {"Estimated peak slip (deg)",L"ffb_peak_slip",8,4,18,1},
    {"Drift damping relief (%)",L"ffb_drift_damp_relief",83,0,95,5},
    {"Simulation force model",L"ffb_sim_enabled",1,0,1,1},
    {"Tyre aligning force (%)",L"ffb_sim_tyre",85,0,100,5},
    {"Mechanical caster (%)",L"ffb_sim_caster",30,0,100,5},
    {"Power steering assist (%)",L"ffb_sim_assist",35,0,100,5},
    {"Estimated wheelbase (cm)",L"ffb_sim_wheelbase",270,180,400,5},
    {"Dynamic damping (%)",L"ffb_sim_dynamic_damping",40,0,100,5},
    {"Static damper gain (%)",L"ffb_sim_static_damping",20,0,100,5},
    {"Minimum damper (%)",L"ffb_sim_min_damping",0,0,100,5},
    {"FFB speed sensitivity (%)",L"ffb_sim_speed_sensitivity",60,0,100,5},
    {"Natural friction (%)",L"ffb_sim_friction",5,0,100,5},
    {"Natural inertia (%)",L"ffb_sim_inertia",0,0,100,5},
    {"Force smoothing (ms)",L"ffb_sim_smoothing_ms",18,0,100,2},
    {"Response gamma (%)",L"ffb_sim_response_gamma",100,50,200,5},
    {"Effects intensity (%)",L"ffb_sim_fx_intensity",45,0,100,5},
    {"Force slew (% motor/sec)",L"ffb_sim_slew",500,100,800,25},
    {"Curb / edge effects (%)",L"ffb_sim_curbs",8,0,100,2},
    {"ABS slip pulse proxy (%)",L"ffb_sim_abs",10,0,100,5},
    {"Minimum force (% motor)",L"ffb_sim_min_force",4,0,12,1},
    {"Virtual soft lock (%)",L"ffb_sim_soft_lock",35,0,100,5},
    {"Steering input filter (ms)",L"steering_filter_ms",0,0,80,2},
    {"Adjust cockpit (EXPERIMENTAL)",L"cab_camera",0,0,1,1},
    {"Seat height (cm)",L"cab_height_cm",0,-30,30,1},
    {"Seat forward / back (cm)",L"cab_forward_cm",0,-40,40,1},
    {"Log visual wheel target",L"visual_wheel_diagnostics",1,0,1,1},
    {"High-speed centre gain (%)",L"steering_high_speed_gain",60,25,100,5},
    {"Steering assist start (km/h)",L"steering_speed_start",40,20,180,10},
    {"Steering assist full (km/h)",L"steering_speed_full",110,40,250,10},
    {"Fallback steering lock (deg)",L"ffb_fallback_lock_deg",35,20,55,1},
    {"High-speed centre stability (%)",L"ffb_centre_stability",85,0,100,5},
    {"Centre control window (deg)",L"ffb_centre_window_deg",40,10,75,5},
    {"Extra centre damping (%)",L"ffb_centre_damping",45,0,100,5},
    {"Real auto P slot (0 = off)",L"trans_p_slot",1,0,7,1},
    {"Realistic handling",L"handling_enable",1,0,1,1},
    {"Brake force (% stock)",L"handling_brake_force",90,65,125,5},
    {"Front brake bias (+/- pp)",L"handling_brake_bias",5,-10,15,1},
    {"Road wheel lock (% stock)",L"handling_steering_lock",85,65,115,5},
    {"Tyre grip (% stock)",L"handling_grip",100,80,120,5},
    {"Front grip bias (+/- pp)",L"handling_traction_bias",0,-10,10,1},
    {"Low-speed slip (% stock)",L"handling_low_speed_loss",100,60,140,5},
    {"Load-aware brake bias (%)",L"handling_ebd",0,0,100,10},
    {"Native stability",L"steering_native_stability",1,0,1,1},
    {"Native correction gain (%)",L"steering_native_gain",100,0,100,10},
    {"Max correction (% lock)",L"steering_native_limit",6,1,12,1},
    {"Enhanced road detail",L"ffb_road_enhanced",1,0,1,1},
    {"Bump intensity (%)",L"ffb_road_bump_gain",150,0,300,10},
    {"Rough surface texture (%)",L"ffb_road_texture_gain",100,0,200,10},
    {"Custom FOV",L"cab_custom_fov",0,0,1,1},
    {"FOV horizontal 16:9 (deg)",L"cab_fov_h",90,50,120,1},
    {"Camera pitch (deg)",L"cab_pitch_deg",0,-20,20,1},
    {"Hide character in cockpit",L"cab_hide_character",1,0,1,1},
    {"Head tracking (FreeTrack)",L"head_tracking_enable",0,0,1,1},
    {"Rotation gain (%)",L"head_rotation_gain",100,0,200,5},
    {"Position gain (%)",L"head_position_gain",100,0,200,5},
    {"Scripted smoothing (ms)",L"head_smoothing_ms",50,0,250,10},
    {"Invert yaw (left/right)",L"head_invert_yaw",0,0,1,1},
    {"Invert pitch (up/down)",L"head_invert_pitch",0,0,1,1},
    {"Invert roll (tilt)",L"head_invert_roll",0,0,1,1},
    {"Invert X (left/right)",L"head_invert_x",0,0,1,1},
    {"Invert Y (up/down)",L"head_invert_y",0,0,1,1},
    {"Invert Z (forward/back)",L"head_invert_z",0,0,1,1},
    {"Auto cockpit / saved seat",L"cab_auto_saved_seat",1,0,1,1},
    {"Camera position update",L"cab_position_update_mode",0,0,1,1},
    {"Head tracking scope",L"head_tracking_scope",0,0,1,1},
    {"Mouse free look",L"cab_mouse_enable",1,0,1,1},
    {"Mouse sensitivity (%)",L"cab_mouse_gain",100,10,300,10},
    {"Mouse return delay (sec)",L"cab_mouse_return_delay",3,1,15,1},
    {"Invert mouse vertical",L"cab_mouse_invert_y",0,0,1,1},
    {"Native smoothing (ms)",L"head_native_smoothing_ms",15,0,100,5},
    {"Native response (%)",L"head_native_response",100,50,180,5},
    {"Native prediction (ms)",L"head_native_prediction_ms",35,0,80,5},
    {"Show transmission mode",L"hud_mode",1,0,1,1},
    {"Show selected gear",L"hud_gear",1,0,1,1},
    {"Show speed",L"hud_speed",1,0,1,1},
    {"Show RPM",L"hud_rpm",1,0,1,1},
    {"Show force feedback",L"hud_ffb",0,0,1,1},
    {"Show control status",L"hud_status",0,0,1,1},
    {"Horizontal position (%)",L"hud_x",70,0,100,1},
    {"Vertical position (%)",L"hud_y",83,0,100,1},
    {"HUD size (%)",L"hud_scale",100,65,140,5},
    {"Background opacity (%)",L"hud_opacity",78,0,100,5},
    {"Neutral rev audio (exp.)",L"neutral_audio_experimental",0,0,1,1},
    {"Moto rotation (deg)",L"moto_effective_degrees",180,180,1800,30},
    {"Boat rotation (deg)",L"boat_effective_degrees",540,180,1800,30},
    {"Moto FFB strength (%)",L"moto_ffb_strength",100,0,100,5},
    {"Boat FFB strength (%)",L"boat_ffb_strength",100,0,100,5},
    {"Auto start engine on accelerator",L"auto_engine_start",1,0,1,1},
    {"Real auto M slot (0 = off)",L"trans_m_slot",4,0,7,1},
    {"Adaptive drift geometry",L"drift_geometry_adaptive",1,0,1,1},
    {"Unreported drift lock (deg)",L"drift_lock_fallback_deg",60,35,85,1},
    {"Drift anti-lock force (%)",L"drift_guard_gain",100,0,100,5},
    {"Clutch engagement range (%)",L"clutch_engagement_width",70,20,90,5},
    {"Clutch engagement curve (%)",L"clutch_coupling_curve",100,50,200,5},
    {"Clutch torque assist (%)",L"clutch_torque_assist",100,0,100,5}
};
int val(int i){return s[i].value;}
udi29::Kind vehicleKind=udi29::Kind::None;
bool moto(){return vehicleKind==udi29::Kind::Moto;}
bool boat(){return vehicleKind==udi29::Kind::Boat;}
bool gearedVehicle(){return vehicleKind==udi29::Kind::Car||moto();}
bool supportedVehicle(){return vehicleKind!=udi29::Kind::None;}
int activeDegrees(){return udi29::degrees(vehicleKind,val(EffectiveDegrees),val(MotoDegrees),val(BoatDegrees));}
bool exclusiveMode(){return val(DirectMode)&&val(ExclusiveMode);}
const char* steeringMode(){if(vehicleKind==udi29::Kind::Moto)return "Moto stock controls";if(vehicleKind==udi29::Kind::Boat)return "Boat stock controls";return exclusiveMode()?"exclusive engine":(val(DirectMode)?(val(Continuity)?"direct + continuity":"direct only"):"PAD fallback");}
bool calibValid(){
    return val(Left)+1000<val(Center)&&val(Center)+1000<val(Right)
      &&std::abs(val(GasFull)-val(GasRest))>1000&&std::abs(val(BrakeFull)-val(BrakeRest))>1000
      &&std::abs(val(ClutchFull)-val(ClutchRest))>1000;
}
void loadSettings(){
    for(auto& i:s)i.value=std::clamp(int(GetPrivateProfileIntW(L"tuning",i.key,i.value,tunePath)),i.lo,i.hi);
    // The configuration now owns the startup Head Tracking state. Default remains OFF only for a new profile.
    wchar_t slot[16]{},migration[16]{};
    GetPrivateProfileStringW(L"tuning",s[AutoPSlot].key,L"",slot,_countof(slot),tunePath);
    // New P selector: choose first available forward position for older profiles.
    if(!slot[0]){
        s[AutoPSlot].value=0;
        for(int k=1;k<=7;k++)if(k!=val(AutoDSlot)&&k!=val(AutoRSlot)&&k!=val(AutoNSlot)&&k!=val(AutoSSlot)&&k!=val(AutoMSlot)){s[AutoPSlot].value=k;break;}
    }
    wchar_t manualSlot[16]{};
    GetPrivateProfileStringW(L"tuning",s[AutoMSlot].key,L"",manualSlot,_countof(manualSlot),tunePath);
    if(!manualSlot[0]){uditrans::Config c{};c.dSlot=val(AutoDSlot);c.rSlot=val(AutoRSlot);c.sSlot=val(AutoSSlot);c.nSlot=val(AutoNSlot);c.pSlot=val(AutoPSlot);s[AutoMSlot].value=uditrans::freeManualSlot(c);}
    GetPrivateProfileStringW(L"tuning",s[FfbCenterStability].key,L"",migration,_countof(migration),tunePath);
    // Migrate only the untouched Alpha15 speed-response defaults.
    if(!migration[0]&&val(SpeedCenterGain)==65&&val(SpeedStart)==60&&val(SpeedFull)==140){
        s[SpeedCenterGain].value=60;s[SpeedStart].value=40;s[SpeedFull].value=110;
    }
}
udiPersist28::Store<Count> tuningStore(tunePath);
bool calibrationDirty=false;
bool saveSettings(){
    const bool ordinary=tuningStore.flush();
    if(!calibrationDirty)return ordinary;
    if(!ordinary||!calibValid())return false;
    const int ids[]={Left,Center,Right,GasRest,GasFull,BrakeRest,BrakeFull,ClutchRest,ClutchFull};
    const wchar_t* keys[_countof(ids)];int values[_countof(ids)];
    for(size_t i=0;i<_countof(ids);++i){keys[i]=s[ids[i]].key;values[i]=val(ids[i]);}
    if(!tuningStore.calibration(keys,values,_countof(ids)))return false;
    calibrationDirty=false;return true;
}
HMODULE self=nullptr; int owner=0,claimMenu=0,claimOff=0,claimHead=0,claimRecovery=0;
bool menu=false,armed=false,pending=false,rawOK=false,supported=false,enabled=false;
bool fg=false,driver=false,road=false,controlsAvailable=false,pedalApi=false,steerProbeApi=false,directSteerApi=false;
int page=0,selection=0;
udisetup32::Wizard setup32;uint64_t readerRetry32=0;bool hardwareConfigured32=false;GUID selectedWheel34{};
char status[150]="OFF - Ctrl+U to open",bridgeStatus[100]="Waiting for reader";
HANDLE bridgeFile=INVALID_HANDLE_VALUE; ULONGLONG retryAt=0,readySince=0,pendingAt=0,lastFrame=0,lastLog=0,lastSampleAt=0;
udiraw::Packet packet{}; uint32_t writer=0; uint64_t lastSample=0;
float steering=0,steeringInput=0,gas=0,brake=0,clutch=0,speed=0,observedS=0,observedG=0,observedB=0;
float steerProbe=0,steerLock=0,previousSteer=0,biasSent=0,previousBias=0;
bool steerProbeOK=false,steerLockOK=false,steerLockReadOK=false;float steerLockRaw=0;
uint64_t vehicleModel=0;
constexpr const wchar_t* cabProfilePath=udipath31::profiles;
uint64_t cabProfileModel=0;
constexpr int profileIds[]={CabHeight,CabDistance,CabFovEnable,CabFov,CabTilt};
constexpr int profileDefaults[]={0,0,0,90,0};
bool profileSetting(int i){for(int id:profileIds)if(i==id)return true;return false;}
void cabSection(wchar_t (&b)[32]){swprintf_s(b,L"car_%016llX",(unsigned long long)cabProfileModel);}
void loadCabProfile(){
    if(!driver||!road||!vehicleModel||vehicleModel==cabProfileModel)return;
    cabProfileModel=vehicleModel;wchar_t section[32];cabSection(section);
    for(int k=0;k<_countof(profileIds);++k){auto& t=s[profileIds[k]];t.value=std::clamp(int(GetPrivateProfileIntW(section,t.key,profileDefaults[k],cabProfilePath)),t.lo,t.hi);}
}
bool saveCabProfile(){
    if(!driver||!road||!cabProfileModel||cabProfileModel!=vehicleModel)return false;
    wchar_t section[32];cabSection(section);bool ok=true;
    for(int id:profileIds){auto& t=s[id];wchar_t x[32];swprintf_s(x,L"%d",t.value);ok=WritePrivateProfileStringW(section,t.key,x,cabProfilePath)&&ok;}
    return ok;
}
uint32_t pedalFaults=0;
bool steerOK=false,gasOK=false,brakeOK=false,lastSteerOK=false,lastGasOK=false,lastBrakeOK=false;
bool steerSent=false,lastSteerSent=false,lastWasDirect=false;
ULONGLONG lastActionAt=0;
int physicalGear=99;double gear=-999,firstGear=-999,rpm=-1;uint32_t state=0,known=0; Entity car{},armedCar{};
FILE* logFile=nullptr; ULONGLONG lastFlush=0;
bool fallbackSent=false,watchRegistered=false,frameCountApi=false,exclusiveApi=false,exclusiveSent=false;
uintptr_t controlCandidate=0,armedControl=0;
int gameFrame=-1,previousGameFrame=-1,frameDelta=-1;
uint64_t frameGaps=0,scriptTicks=0;
std::atomic<bool> watchActive{false};
std::atomic<uint64_t> watchA{0},watchB{0},watchTotal{0},watchOwn{0},watchZero{0};
void steerWatch(uint64_t,const uint64_t* args,int argc,const uint64_t*){
    watchTotal.fetch_add(1,std::memory_order_relaxed);
    if(!args||argc<3||!watchActive.load(std::memory_order_acquire))return;
    if(args[0]!=watchA.load(std::memory_order_relaxed)||args[1]!=watchB.load(std::memory_order_relaxed))return;
    watchOwn.fetch_add(1,std::memory_order_relaxed);
    uint32_t bits=static_cast<uint32_t>(args[2]);float value=0;
    std::memcpy(&value,&bits,sizeof(value));
    if(std::isfinite(value)&&std::abs(value)<.005f)watchZero.fetch_add(1,std::memory_order_relaxed);
}
void sampleFrame(){
    ++scriptTicks;frameDelta=-1;
    if(!frameCountApi)return;
    const int f=MISC::GET_FRAME_COUNT();
    if(f<0){gameFrame=previousGameFrame=-1;return;}
    gameFrame=f;
    if(previousGameFrame>=0&&f>=previousGameFrame&&f-previousGameFrame<1000){
        frameDelta=f-previousGameFrame;
        if(armed&&frameDelta>1)frameGaps+=static_cast<uint64_t>(frameDelta-1);
    }
    previousGameFrame=f;
}
void say(const char* x){strncpy_s(status,x,_TRUNCATE);char b[220];snprintf(b,sizeof(b),"UDI Wheel: %s",status);modLog(b);}
bool autoInhibit=false;uint64_t resumeAt=0;
void resetStraightLine();
float straightLineCorrection(uint64_t now);
void straightLineUi(float x,float y);
void clearNativeClutchInput();
void off(const char* why){
    clearNativeClutchInput();
    udiAudio27::clear();
    resetStraightLine();
    const bool manual=strstr(why,"emergency")||strstr(why,"stopped by user");
    if(manual){autoInhibit=true;enabled=false;}
    exclusive::clear();armedControl=0;exclusiveSent=false;watchActive.store(false,std::memory_order_release);
    bool was=armed||pending;armed=false;pending=enabled;readySince=0;armedCar={};
    steerOK=gasOK=brakeOK=steerSent=fallbackSent=false;biasSent=0;
    resumeAt=GetTickCount64()+(enabled?500:0);
    if(enabled){char b[150];snprintf(b,sizeof b,"PAUSED - %s",strncmp(why,"OFF - ",6)==0?why+6:why);if(was||strcmp(status,b))say(b);}
    else if(was||strcmp(status,why))say(why);
}
bool focus(){DWORD p=0;auto w=GetForegroundWindow();if(w)GetWindowThreadProcessId(w,&p);return p==GetCurrentProcessId();}
HANDLE rawMapping=nullptr;const udiraw::Shared* rawShared=nullptr;uint64_t mappingRetry=0;int rawSource=0;
void closeBridge(){if(bridgeFile!=INVALID_HANDLE_VALUE){CloseHandle(bridgeFile);bridgeFile=INVALID_HANDLE_VALUE;}}
bool readBridge(ULONGLONG now){
    rawSource=0;
    if(!rawShared&&now>=mappingRetry){
        mappingRetry=now+350;
        rawMapping=OpenFileMappingW(FILE_MAP_READ,FALSE,udiraw::mappingName);
        if(rawMapping){rawShared=static_cast<const udiraw::Shared*>(MapViewOfFile(rawMapping,FILE_MAP_READ,0,0,sizeof(udiraw::Shared)));if(!rawShared){CloseHandle(rawMapping);rawMapping=nullptr;}}
    }
    udiraw::Packet p{};bool got=rawShared&&udiraw::snapshot(rawShared,p)&&udiraw::compatible(p);
    if(got&&p.tickMs&&p.tickMs<=GetTickCount64()&&GetTickCount64()-p.tickMs>udiraw::maxAgeMs)got=false;
    if(got)rawSource=1;
    else {
        if(bridgeFile==INVALID_HANDLE_VALUE){
            if(now<retryAt)return false;
            retryAt=now+350;bridgeFile=bridge::openReader();
            if(bridgeFile==INVALID_HANDLE_VALUE){snprintf(bridgeStatus,sizeof(bridgeStatus),"Reader file unavailable (Win32 %lu)",GetLastError());return false;}
        }
        if(!bridge::read(bridgeFile,p)&&!bridge::read(bridgeFile,p)){strcpy_s(bridgeStatus,"File open; missing or incomplete packets");closeBridge();return false;}
        rawSource=2;
    }
    // Read the clock AFTER the packet: a concurrent writer can publish after the script frame began.
    now=GetTickCount64();packet=p;
    if(!udiraw::ready(p,now)){
        snprintf(bridgeStatus,sizeof(bridgeStatus),"Packet not ready / stale (flags=%u)",p.flags);
        return false;
    }
    if(writer!=p.writerPid){if(armed||pending)off("OFF - reader restarted");writer=p.writerPid;lastSample=0;lastSampleAt=now;}
    if(p.sample!=lastSample){lastSample=p.sample;lastSampleAt=now;}
    if(now-lastSampleAt>200){strcpy_s(bridgeStatus,"Reader not updating");return false;}
    strcpy_s(bridgeStatus,"Wheel connected | identifying device");
    float newSteering=curves::steer(p.wheel,val(Left),val(Center),val(Right),val(Dead)/1000.f,val(Anti)/100.f,val(Gamma)/100.f,val(Gain)/100.f*float(val(PhysicalDegrees))/float(activeDegrees()),val(Invert)!=0);
    static uint64_t inputFilterAt=0;
    float inputDt=inputFilterAt&&now>inputFilterAt?float(now-inputFilterAt)/1000.f:0;
    if(val(SteerFilter)>0&&armed&&inputDt>0&&inputDt<.10f)
        steeringInput+=(newSteering-steeringInput)*(1.f-std::exp(-inputDt/(val(SteerFilter)*.001f)));
    else steeringInput=newSteering;
    steering=steeringInput;
    inputFilterAt=now;
    gas=curves::pedal(p.gas,val(GasRest),val(GasFull),val(GasDead)/100.f,val(GasGamma)/100.f);
    brake=curves::pedal(p.brake,val(BrakeRest),val(BrakeFull),val(BrakeDead)/100.f,val(BrakeGamma)/100.f);
    clutch=curves::pedal(p.clutch,val(ClutchRest),val(ClutchFull),val(ClutchDead)/100.f,val(ClutchGamma)/100.f);
    physicalGear=udiraw::gear(p.gearMask);
    return true;
}
bool checkNatives(){
    for(uint64_t n:{0x6471F11FF69D8A77ull,0xE5D157829F6B52FEull,0x8F49AC9944BF22DDull,0x5ACC207E04945AEFull,0x6DEF2C9A2589560Cull,0x53852E42645E00E9ull,0xB7CB1BED799F158Eull,0x045C4FA1175DA798ull,0x13ADF63AA47B2F63ull})
        if(!nativeExists(n))return false;
    return true;
}
void vehicle(){
    controlCandidate=0;car={};driver=road=false;vehicleKind=udi29::Kind::None;speed=0;gear=firstGear=-999;rpm=-1;observedS=observedG=observedB=0;steerProbe=steerLock=0;steerProbeOK=steerLockOK=steerLockReadOK=false;steerLockRaw=0;vehicleModel=0;
    fg=focus();state=gameState(&known);
    if(!supported||!controlsAvailable||!fg||(state&~VH_STATE_MENU))return;
    Entity ped=PLAYER::PLAYER_PED_ID();if(!ped.valid())return;
    Entity v=PED::GET_VEHICLE_PED_IS_USING(ped,FALSE);if(!v.valid())return;
    if(VEHICLE::GET_PED_IN_VEHICLE_SEAT(v,-1)!=ped)return;
    driver=true;car=v;
    // The local SDK's GET_ENTITY_MODEL wrapper is only 32 bits; this game uses 64-bit model keys.
    auto model=vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull,v);
    vehicleKind=udi29::classify(VEHICLE::IS_THIS_MODEL_A_CAR(model)!=0,false,model);
    if(vehicleKind==udi29::Kind::None){
    bool isBoat=(nativeExists(0xA48BC4EA86630383ull)&&(vh::invoke<uint64_t>(0xA48BC4EA86630383ull,model)&0xff)!=0)||(nativeExists(0xB9874E62FB539C94ull)&&(vh::invoke<uint64_t>(0xB9874E62FB539C94ull,model)&0xff)!=0);
    if(isBoat)vehicleKind=udi29::Kind::Boat;
    }
    road=vehicleKind==udi29::Kind::Car;
    vehicleModel=model;
    // Read-only getter of the steering property. NOT a measured road-wheel angle.
    // Log it with model handling lock for offline validation, never use it to drive.
    if(road&&steerProbeApi){
        if(exclusiveApi)exclusive::beginProbe();
        float p=vh::invoke<float>(0x44C7D18B3358FD04ull,v);
        if(exclusiveApi)controlCandidate=exclusive::endProbe();
        if(std::isfinite(p)&&std::abs(p)<=3.141593f){steerProbe=p;steerProbeOK=true;}
    }
    if(gearedVehicle()){
        float l=0;
        steerLockReadOK=vehicleHandlingGet(v,VH_HANDLING_STEERING_LOCK,&l)!=0;steerLockRaw=std::isfinite(l)?l:0;
        if(steerLockReadOK&&std::isfinite(l)&&l>0.01f&&l<1.571f){steerLock=l;steerLockOK=true;}
    }
    speed=ENTITY::GET_ENTITY_SPEED(v);
    if(!std::isfinite(speed)||speed<0){road=false;vehicleKind=udi29::Kind::None;speed=0;}
    double n=0;if(gameFieldGet(v,"vehicle.gearbox.current_gear",&n)&&std::isfinite(n))gear=n;
    if(gameFieldGet(v,"vehicle.gearbox.first_forward_gear",&n)&&std::isfinite(n))firstGear=n;
    if(gameFieldGet(v,"vehicle.engine.speed",&n)&&std::isfinite(n))rpm=n*9.5492965855;
    observedS=PAD::GET_CONTROL_UNBOUND_NORMAL(0,steerAction);
    observedG=PAD::GET_CONTROL_UNBOUND_NORMAL(0,boat()?boatGasAction:gasAction);
    observedB=PAD::GET_CONTROL_UNBOUND_NORMAL(0,boat()?boatBrakeAction:brakeAction);
}
int topInput(){char name[128]{};return inputOwnerTop(name,sizeof(name));}
bool drivingUiOK(){return udiui::drivingAllowed(state,VH_STATE_MENU,topInput(),owner,menu);}
cabcam::Camera cockpit;
udihead::Reader headTracker;
stockhead25::Native stockHead;
udimouse::Reader cameraMouse;
constexpr const wchar_t* mouseExe=udipath31::mouse;
float mouseDX=0,mouseDY=0;int mouseSource=0;
void mouseStep(bool prepare,bool capture,uint64_t now){
    mouseDX=mouseDY=0;mouseSource=0;
    auto d=cameraMouse.poll(prepare,capture,now,mouseExe,GetCurrentProcessId());
    if(!prepare)return;
    mouseSource=cameraMouse.state;
    if(!capture)return;
    if(d.live){mouseDX=d.x;mouseDY=d.y;mouseSource=2;}
    else if(nativeExists(0xACD84A9C13C36472ull)){
        // Read-only fallback while helper connects; never mix the two sources.
        float x=PAD::GET_CONTROL_NORMAL(0,joaat("INPUT_LOOK_LR")),y=PAD::GET_CONTROL_NORMAL(0,joaat("INPUT_LOOK_UD"));
        const float dt=lastFrame?std::clamp(float(now-lastFrame)*.001f,0.f,.05f):.016f;
        if(std::isfinite(x)&&std::isfinite(y)){mouseDX=std::clamp(x,-1.f,1.f)*1166.67f*dt;mouseDY=std::clamp(y,-1.f,1.f)*1166.67f*dt;mouseSource=3;}
    }
}
udihead::Config headConfig(){
    return {val(HeadRotation)*.01f,val(HeadTranslation)*.01f,float(val(HeadSmoothing)),val(HeadInvertYaw)!=0,val(HeadInvertPitch)!=0,val(HeadInvertRoll)!=0,val(HeadInvertX)!=0,val(HeadInvertY)!=0,val(HeadInvertZ)!=0};
}
std::atomic<bool> cabF7{false};
FILE* cameraLog=nullptr;
FILE* cabLog=nullptr;bool boneApi=false;
HANDLE ffbStatusFile=INVALID_HANDLE_VALUE;
ffb::MotorStatus liveFfbStatus{};bool liveFfbValid=false;uint64_t liveFfbPoll=0,liveFfbRetry=0,liveClipAt=0;
void pollFfbStatus(uint64_t now){
    if(!armed||!val(FfbEnable)){liveFfbValid=false;liveClipAt=0;return;}
    if(liveFfbPoll&&now-liveFfbPoll<50)return;
    liveFfbPoll=now;
    if(ffbStatusFile==INVALID_HANDLE_VALUE&&now>=liveFfbRetry){ffbStatusFile=ffb::openStatus(false);liveFfbRetry=now+350;}
    ffb::MotorStatus report{};
    liveFfbValid=ffbStatusFile!=INVALID_HANDLE_VALUE&&ffb::readStatus(ffbStatusFile,report,now,GetCurrentProcessId(),writer);
    if(liveFfbValid){liveFfbStatus=report;if(report.clipping)liveClipAt=now;}
}
bool safe(){
    return fg&&drivingUiOK()&&driver&&supportedVehicle()&&rawOK&&(!road||(pedalApi&&(!exclusiveMode()||(exclusiveApi&&controlCandidate!=0))&&(!val(DirectMode)||exclusiveMode()||directSteerApi)))&&calibValid()&&(CAM::IS_GAMEPLAY_CAM_RENDERING()||cockpit.owns(car,GetTickCount64()));
}
const char* whyNot(){
    if(!supported)return "Unsupported game build";
    if(!controlsAvailable)return "Native API unavailable";
    if(road&&!pedalApi)return "Vehicle pedal API unavailable";
    if(road&&exclusiveMode()&&!exclusiveApi)return "Exclusive engine hook unavailable (see Diagnostics)";
    if(road&&val(DirectMode)&&!exclusiveMode()&&!directSteerApi)return "Direct steer native unavailable";
    if(!fg)return "Game is not foreground";
    if(!rawOK)return "Start WheelReader / check file bridge";
    if(!calibValid())return "Invalid axis calibration";
    if(!driver)return "Sit in the driver seat";
    if(!supportedVehicle())return "Car, Moto or Boat driver seat required";
    if(road&&exclusiveMode()&&!controlCandidate)return "Cannot confirm current car steering component";
    if(state&~VH_STATE_MENU)return "Game not in driving state";
    if(!drivingUiOK())return "Another menu is open";
    return "Ready - reconnecting controls";
}
void start(){
    autoInhibit=false;
    if(!supported||!controlsAvailable||(road&&(!pedalApi||(exclusiveMode()&&!exclusiveApi)||(val(DirectMode)&&!exclusiveMode()&&!directSteerApi)))){say(whyNot());return;}
    if(enabled)return;
    enabled=true;exclusive::clear();armedControl=0;pending=true;armed=false;readySince=0;resumeAt=0;pendingAt=GetTickCount64();say("WAIT - control enabled; waiting for driving context");
}
udiBox::Snapshot transView{};udiBox::Session transSession;
uditrans::Logic transLogic;uditrans::Command transCommand{};
uditrans::Config transConfig();
udi091::RevGuard revGuard091;udi091::ClutchAssist clutchAssist091;float physicalRev091=-1.f;
bool nativeFreeRev091=false;
bool engineApi=false,engineOff=false;Entity engineCar{};uint64_t engineActionAt=0,engineStartSuppressUntil=0;
void autoEngineStep(uint64_t now,bool gasEdge,bool keyboardGas){
    static Entity pedalOwner{};static bool releaseSeen=false;
    if(pedalOwner!=car){pedalOwner=car;releaseSeen=false;}
    if(!val(AutoEngineStart)||!rawOK||!driver||!gearedVehicle()||!fg||menu||keyboardGas||autoInhibit){releaseSeen=false;return;}
    if(gas<.025f){releaseSeen=true;return;}
    if(!gasEdge||!releaseSeen)return;
    releaseSeen=false;
    const udi31::StartInput input{val(AutoEngineStart)!=0,safe()&&!keyboardGas,driver,gearedVehicle(),engineApi,engineOff,std::isfinite(rpm)&&rpm>=0,gasEdge,physicalGear==0,uditrans::clutchShiftReady(clutch,transConfig()),val(TransMode)==uditrans::HPattern&&val(TransWrites),menu,autoInhibit,float(rpm),speed,enabled||val(AutoSwitch)!=0,now>=engineActionAt?now-engineActionAt:0};
    if(!udi31::shouldStart(input))return;
    VEHICLE::SET_VEHICLE_ENGINE_ON(car,TRUE,TRUE,FALSE);
    engineOff=false;engineCar=car;engineActionAt=now;engineStartSuppressUntil=now+220;transLogic.restart();
    modLog("UDI auto engine start: accelerator edge, stopped, interlocks verified");say("Engine auto start requested");
}
void engineToggle(uint64_t now){
    if(!engineApi||!driver||!gearedVehicle()||!fg||!drivingUiOK()||speed>.35f||gas>.05f||now-engineActionAt<400){say("Engine toggle: stop and release gas");return;}
    bool turnOn=engineOff||rpm<250;
    if(turnOn&&val(TransMode)==uditrans::HPattern&&physicalGear!=0&&!uditrans::clutchShiftReady(clutch,transConfig())){say("Select neutral or press clutch to start");return;}
    VEHICLE::SET_VEHICLE_ENGINE_ON(car,turnOn,TRUE,!turnOn);engineOff=!turnOn;engineCar=car;engineActionAt=now;
    if(turnOn)transLogic.restart();say(turnOn?"Engine start requested":"Engine stop requested");
}
udimap::Mapper mapper;
bool mappedAllowed(int a){
    if(!menu)return true;
    const int k=mapper.binding[a].vk;
    return k!=VK_LEFT&&k!=VK_RIGHT&&k!=VK_UP&&k!=VK_DOWN&&k!=VK_RETURN&&k!=VK_ESCAPE&&k!=VK_BACK&&k!=VK_DELETE;
}
bool mappedPressed(int a){return mappedAllowed(a)&&mapper.pressed[a];}
bool mappedHeld(int a){return mappedAllowed(a)&&mapper.isHeld(a);}

bool transProbeOK=false,transApplied=false;uint64_t transProbeAt=0,transLogAt=0;FILE* transLog=nullptr;
float requestedGas=0,requestedBrake=0,audioLoadRequested=0;
void clearNativeClutchInput(){
    // End an active native free-rev pedal lease before returning the clutch to stock.
    if(nativeFreeRev091&&transSession.owned&&transSession.original.entity.valid()){
        vehiclePedal(transSession.original.entity,VH_PEDAL_GAS,0.f,55);
        udiBox::signedThrottle(transSession.original,0.f,55);
    }
    nativeFreeRev091=false;udiClutch091::clear();
}
bool transRelease(){clearNativeClutchInput();udiAudio27::clear();revGuard091.reset();clutchAssist091.reset();physicalRev091=-1.f;bool ok=true;if(transSession.owned){ok=transSession.release();modLog(ok?"UDI drivetrain: stock range restored":"UDI drivetrain: restore failed or entity gone");}transLogic.reset();transApplied=false;return ok;}
uditrans::Config transConfig(){return {val(TransMode),val(AutoDSlot),val(AutoRSlot),val(AutoSSlot),val(ClutchThreshold)/100.f,val(ClutchBite)/100.f,val(StallEnable)!=0&&engineApi,val(AutoNSlot),val(SportBias)/100.f,val(CoastAssist)/100.f,val(AutoPSlot),val(AutoMSlot),val(ClutchWidth)/100.f,val(ClutchCouplingCurve)/100.f};}
uditrans::Input transInput(ULONGLONG now){
    uditrans::Input i{};i.speed=speed;i.rpm=float(rpm);i.gas=now<engineStartSuppressUntil?0.f:gas;i.brake=brake;i.clutch=clutch;i.slot=physicalGear;i.now=now;i.hand=mappedHeld(udimap::Handbrake)||(!menu&&(GetAsyncKeyState(VK_SPACE)&0x8000));i.shiftUp=armed&&!menu&&mappedPressed(udimap::ShiftUp);i.shiftDown=armed&&!menu&&mappedPressed(udimap::ShiftDown);
    if(transProbeOK){i.current=transView.logical(transView.now);i.top=transView.count-transView.first;i.reverse=transView.reverse>=0&&!moto();
        i.redline=transView.redline;i.idle=transView.idle;
        for(int k=1;k<=i.top;k++)i.ratios[k]=transView.ratio[transView.first+k-1];}
    return i;
}
void transProbe(ULONGLONG now){
    if(!driver||!gearedVehicle()||!fg){transProbeOK=false;transView={};return;}
    if(!armed&&now-transProbeAt<100)return;
    transProbeAt=now;transProbeOK=udiBox::probe(car,transView);
}
bool transDrive(ULONGLONG now){
    transApplied=false;physicalRev091=-1.f;requestedGas=now<engineStartSuppressUntil?0.f:gas;requestedBrake=brake;
    if(!val(TransWrites)){clearNativeClutchInput();if(transSession.owned&&!transRelease()){off("OFF - stock gearbox restore failed");return false;}if(transProbeOK)transCommand=transLogic.step(transInput(now),transConfig());return true;}
    if(!transProbeOK){clearNativeClutchInput();revGuard091.reset();clutchAssist091.reset();
        if(transSession.owned){off("OFF - gearbox verification lost");return false;}
        transCommand={};if(road&&val(TransMode)!=uditrans::Simple)requestedGas=0;return true;}
    if(val(TransMode)==uditrans::Real&&!uditrans::slotsOK(transConfig())){
        if(transSession.owned&&!transRelease()){off("OFF - stock gearbox restore failed");return false;}
        transCommand={};requestedGas=0;revGuard091.reset();clutchAssist091.reset();
        if(strcmp(status,"Selector slots invalid - stock gearbox")!=0)say("Selector slots invalid - stock gearbox");
        return true;
    }
    transCommand=transLogic.step(transInput(now),transConfig());
    if(transCommand.stallRequest&&engineApi&&!engineOff){VEHICLE::SET_VEHICLE_ENGINE_ON(car,FALSE,TRUE,TRUE);engineOff=true;engineCar=car;engineActionAt=now;say("Engine stalled - press clutch or neutral, use engine start button");}
    if(engineOff){transCommand.gas=0;transCommand.rev=-1;transCommand.engagement=0;transCommand.ownClutch=true;}
    const bool wantsOpen=transCommand.ownClutch&&transCommand.engagement<=.005f;
    const bool manual=val(TransMode)==uditrans::HPattern;
    const bool neutral=transCommand.selection==uditrans::Neutral;
    const bool parking=transCommand.selection==uditrans::Parking;
    const bool nativeOwn=transCommand.ownClutch&&(manual||neutral||parking);
    if(!nativeOwn&&nativeFreeRev091)clearNativeClutchInput();
    udiClutch091::publish(nativeOwn,udiBox::image,transView.address,transView.ecs,transView.clutchType,
        transCommand.engagement,now);
    const auto nd=udiClutch091::diagnostics(now);
    const bool nativeClutch=nativeOwn&&nd.active;
    const float rawGas=now<engineStartSuppressUntil?0.f:gas;
    nativeFreeRev091=udiClutch091::freeRev(nd.openConfirmed&&wantsOpen,neutral,manual&&transCommand.gear!=0,
        transCommand.rejected,!engineOff,parking,rawGas);
    // Native engine throttle is the primary way to rev. If it cannot raise
    // real RPM enough, assist the physical engine speed only after the actual
    // slip solver has repeatedly proved its torque output zero.
    const bool legacyAllowed=revGuard091.update(now,wantsOpen,transView.clutchA,transView.clutchB,transView.open,speed,brake);
    const bool needsRpmAssist=nativeFreeRev091&&rawGas>.05f&&nd.openAge>=250&&transCommand.rev>0&&
        std::isfinite(rpm)&&float(rpm)+550.f<transCommand.rev;
    const bool allowRev=!engineOff&&!parking&&!transCommand.rejected&&(needsRpmAssist||(!nativeClutch&&legacyAllowed));
    const bool manualGear=manual&&transCommand.gear!=0&&transCommand.ownClutch;
    const float torqueScale=nd.confirmed?(clutchAssist091.reset(),1.f):
        clutchAssist091.update(now,manualGear,transCommand.engagement,transView.clutchA,transView.clutchB,val(ClutchTorqueAssist)/100.f);
    if(!transSession.apply(transView,transCommand,allowRev,nativeClutch)){off("OFF - gearbox command refused");return false;}
    if(allowRev&&transSession.clutchReadbackOK&&transCommand.rev>=0)physicalRev091=transCommand.rev;
    transApplied=true;requestedGas=transCommand.gas*torqueScale;requestedBrake=transCommand.brake;
    if(nativeFreeRev091)requestedGas=(road&&transCommand.gear==-1)?-rawGas:rawGas;
    else if(nd.confirmed&&manualGear&&!wantsOpen&&!engineOff&&!transCommand.rejected&&transCommand.engagement<.05f&&brake<=.08f)
        requestedGas=(road&&transCommand.gear==-1)?-rawGas:rawGas;
    // Restored the original Alpha25 pedal command exactly.
    // Audio requests are published separately, after the drive call.
    if(transCommand.selection!=uditrans::Neutral||transCommand.rejected||gas<=.025f)udiAudio27::clear();
    return true;
}
void revAudioStep(ULONGLONG now){
    const bool ready=val(RevAudio)&&armed&&fg&&driver&&road&&udiBox::layoutOK;
    audioLoadRequested=udiAudio27::eligible(ready,armed,transProbeOK,transApplied,!engineOff,transCommand,speed,gas,transView.redline);
    udiAudio27::tick(ready,udiBox::image,transProbeOK?transView.ecs:0,audioLoadRequested,now);
}
void transRecord(ULONGLONG now){
    if(!transLog||now-transLogAt<50)return;transLogAt=now;
    const auto audio=udiAudio27::diagnostics();
    const auto nc=udiClutch091::diagnostics(now);
    fprintf(transLog,"%llu,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%u,%.3f,%.3f,%u,%d,%d,%d,%d,%.3f,%d,%d,%.4f,%.2f,%d,%.4f,%llu,%llu,%llu,%.4f,%.4f,%d,%.2f,%d,%llu,%.4f,%.4f,%d,%.2f,%d,%d,%d,%d,%d,%d,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%.4f,%.4f,%.4f,%llu,clutch_r2\n",
        (unsigned long long)now,armed,val(TransWrites),val(TransMode),udiBox::layoutOK,transProbeOK,transApplied,
        physicalGear,transProbeOK?transView.logical(transView.now):99,transView.target,transView.count,transView.first,transView.reverse,
        transCommand.selection,transCommand.gear,speed,gas,brake,clutch,requestedGas,requestedBrake,transCommand.rejected,mapper.current.count,transView.clutchA,transView.clutchB,static_cast<unsigned>(transView.open),transView.lo,transView.hi,transCommand.low,transCommand.high,transCommand.engagement,transCommand.coastApplied,val(RevAudio),0.0,transCommand.rev,audio.state,audioLoadRequested,(unsigned long long)audio.first,(unsigned long long)audio.second,(unsigned long long)audio.changed,audio.before,audio.after,int(vehicleKind),physicalRev091,revGuard091.allowed,(unsigned long long)revGuard091.verifiedMs(now),clutchAssist091.scale,clutchAssist091.mismatch,transSession.clutchReadbackOK,float(rpm),transView.clutchType,nc.state,nc.active,nc.confirmed,nc.openConfirmed,nativeFreeRev091,
        (unsigned long long)nc.postHits,(unsigned long long)nc.flagHits,(unsigned long long)nc.solveHits,(unsigned long long)nc.torqueHits,(unsigned long long)nc.zeroHits,(unsigned long long)nc.resetHits,(unsigned long long)nc.corrected,nc.lastPre,nc.lastApplied,nc.lastTorque,(unsigned long long)nc.openAge);
    if(!armed||now%500<50)fflush(transLog);
}
void drive(ULONGLONG now){
    steerOK=gasOK=brakeOK=steerSent=fallbackSent=exclusiveSent=false;biasSent=0;
    if(armed&&(!safe()||car!=armedCar||(road&&exclusiveMode()&&controlCandidate!=armedControl)||(lastFrame&&now-lastFrame>300))){
        const char* reason=!fg?"OFF - game focus lost":!rawOK?"OFF - reader data unavailable":!drivingUiOK()?"OFF - another menu / game UI":!driver||!supportedVehicle()?"OFF - left supported driver seat":car!=armedCar?"OFF - vehicle changed":road&&exclusiveMode()&&controlCandidate!=armedControl?"OFF - steering component changed":lastFrame&&now-lastFrame>300?"OFF - script frame gap":"OFF - driving context not verified";
        off(reason);return;
    }
    if(!armed&&enabled){
        pending=true;
        if(!safe()||now<resumeAt){readySince=0;return;}
        if(!readySince)readySince=now;
        if(now-readySince>=180){armed=true;pending=false;armedCar=car;armedControl=controlCandidate;transLogic.reset();
            watchA.store(car.a,std::memory_order_relaxed);watchB.store(car.b,std::memory_order_relaxed);
            watchActive.store(true,std::memory_order_release);
            say(boat()?"ON - boat controls":moto()?"ON - motorcycle controls / verified transmission":exclusiveMode()?"ON - exclusive engine steering (test)":(val(DirectMode)?(val(Continuity)?"ON - direct steer + continuity test":"ON - direct steer only"):"ON - PAD steer fallback / direct pedals"));}
    }
    if(!armed)return;
    const auto commandNow=GetTickCount64();
    unsigned lease=udi30::lease(packet.tickMs,commandNow);
    if(!lease){off("OFF - input watchdog expired");return;}
    if(!road){
        if(moto()){
            if(!transDrive(now))return;
        }else{
            if(transSession.owned&&!transRelease()){off("OFF - could not release car gearbox");return;}
            transApplied=false;requestedGas=gas;requestedBrake=brake;
        }
        lease=udi30::lease(packet.tickMs,GetTickCount64());if(!lease){off("OFF - input watchdog expired");return;}
        exclusive::clear();fallbackSent=true;
        // Generic steering already worked on boats; use dedicated maritime pedals.
        steerSent=steerOK=PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,steerAction,steering)!=0;
        gasOK=PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,boat()?boatGasAction:gasAction,std::clamp(requestedGas,0.f,1.f))!=0;
        brakeOK=PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,boat()?boatBrakeAction:brakeAction,std::clamp(requestedBrake,0.f,1.f))!=0;
        lastSteerOK=steerOK;lastSteerSent=steerSent;lastWasDirect=false;lastGasOK=gasOK;lastBrakeOK=brakeOK;lastActionAt=now;
        if(!steerOK||!gasOK||!brakeOK){++pedalFaults;off("OFF - stock vehicle control refused");}
        return;
    }
    if(!transDrive(now))return;
    lease=udi30::lease(packet.tickMs,GetTickCount64());if(!lease){off("OFF - input watchdog expired");return;}
    // Direct-only mode makes no PAD call. Continuity is an optional experimental PAD baseline.
    // The named steer-bias native is renewed while armed. Earlier RAGE behavior
    // releases this override when calls stop; that must be checked in GTA VI.
    // Configurable speed-sensitive centre response was applied before driving. The native has a void return.
    if(exclusiveMode()){
        // No PAD steering or bias action in this mode. Publish an absolute
        // scalar for the verified engine reader, including between script ticks.
        // Preserve the driver's calibrated command exactly. Reintroduce only
        // a corroborated, bounded portion of the stock counter-yaw property.
        const float driverBias=directsteer::bias(steering);
        biasSent=udistraight::command(driverBias,straightLineCorrection(now));
        exclusiveSent=exclusive::publish(armedControl,biasSent,GetTickCount64(),lease);
        steerSent=steerOK=exclusiveSent;
    }else if(val(DirectMode)){
        resetStraightLine();
        if(val(Continuity)){
            fallbackSent=true;
            steerOK=PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,steerAction,steering)!=0;
        }
        biasSent=directsteer::bias(steering);
        VEHICLE::SET_VEHICLE_STEER_BIAS(car,biasSent);
        steerSent=true; // dispatched, not an acknowledgement or physical proof
    }else{
        resetStraightLine();
        steerOK=PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,steerAction,steering)!=0;
        steerSent=true;
    }
        // Direct documented driver-control API, never a virtual controller.
    // A pulse expires within the 150ms lease and 200ms raw input watchdog.
    // Independent pedals: no artificial brake override or throttle reduction.
    lease=udi30::lease(packet.tickMs,GetTickCount64());if(!lease){off("OFF - input watchdog expired");return;}
    gasOK=requestedGas<0?udiBox::signedThrottle(transView,requestedGas,int(lease)):vehiclePedal(car,VH_PEDAL_GAS,requestedGas,int(lease))!=0;
    brakeOK=vehiclePedal(car,VH_PEDAL_BRAKE,requestedBrake,int(lease))!=0;
    lastSteerOK=steerOK;lastSteerSent=steerSent;lastWasDirect=val(DirectMode)!=0;lastGasOK=gasOK;lastBrakeOK=brakeOK;lastActionAt=now;
    if(!steerSent||((!val(DirectMode)||fallbackSent)&&!steerOK)||!gasOK||!brakeOK){
        ++pedalFaults;
        char msg[100];snprintf(msg,sizeof(msg),"OFF - command refused (S:%d A:%d B:%d)",val(DirectMode)&&!fallbackSent?steerSent:steerOK,gasOK,brakeOK);
        off(msg); // stop renewing every short-lived input
    }
}
const char* gearName(int g){switch(g){case -1:return "R";case 0:return "N";case 1:return "1";case 2:return "2";case 3:return "3";case 4:return "4";case 5:return "5";case 6:return "6";case 7:return "7";default:return "?";}}
void rect(float x,float y,float w,float h,uint32_t c){drawRect(x,y,w,h,c);}
void label(const char* text,float x,float y,float size=.019f,uint32_t c=white,int align=0){drawText(text,x,y,size,c,align);}
void meter(const char* text,float value,float x,float y,bool centered=false){
    label(text,x,y,.016f,muted);float bx=x+.100f,ww=.14f;
    rect(bx,y+.004f,ww,.012f,0x333333FF);
    if(centered){rect(bx+ww*.5f,y+.003f,.001f,.014f,white);float m=std::clamp(value,-1.f,1.f)*ww*.5f;rect(bx+ww*.5f+std::min(m,0.f),y+.004f,std::abs(m),.012f,accent);}
    else rect(bx,y+.004f,ww*std::clamp(value,0.f,1.f),.012f,accent);
    char b[20];snprintf(b,sizeof(b),"%+.0f%%",value*100.f);label(b,x+.274f,y,.016f,white,2);
}
struct Row{const char* label;int setting;int action;};
constexpr int OPEN=100,BACK=101,START=102,STOP=103,SAVE=104,CAPTURE=105,CLOSE=106,LINEAR=107,SIMRESET=108,HANDLINGRESET=109,CABRESET=110,HUDRESET=111,SHORTMENU=112,SHORTHEAD=113,SHORTRESET=114,HWSETUP=115,FFBVERIFY=116,FFBCLEAR=117;
const Row mainRows[]={{"Hardware setup (wheel / pedals)",-1,HWSETUP},{"START wheel control", -1,START},{"STOP wheel control", -1,STOP},{"Steering", -1,1},{"Vehicle profiles (Car / Moto / Boat)",-1,19},{"Pedals", -1,2},{"Calibration", -1,3},{"Transmission & clutch", -1,4},{"Force feedback & assists", -1,5},{"Controls / button mapping",-1,8},{"Cockpit camera / wheel",-1,10},{"Head tracking",-1,16},{"Realistic handling",-1,14},{"Diagnostics", -1,6},{"Driving HUD",-1,17},{"Keyboard shortcuts",-1,18},{"Save tuning", -1,SAVE},{"Close menu", -1,CLOSE}};
const Row steerRows[]={{"",DirectMode,0},{"",ExclusiveMode,0},{"",Continuity,0},{"",Dead,0},{"",Anti,0},{"",Gamma,0},{"",Gain,0},{"",Invert,0},{"",PhysicalDegrees,0},{"",EffectiveDegrees,0},{"",SteerFilter,0},{"",SpeedCenterGain,0},{"",SpeedStart,0},{"",SpeedFull,0},{"Straight-line stability",-1,15},{"Reset linear input (1:1)", -1,LINEAR},{"Back", -1,BACK}};
const Row pedalRows[]={{"",GasDead,0},{"",GasGamma,0},{"",BrakeDead,0},{"",BrakeGamma,0},{"",ClutchDead,0},{"",ClutchGamma,0},{"",ClutchThreshold,0},{"Back", -1,BACK}};
const Row calRows[]={{"Capture wheel LEFT",Left,CAPTURE},{"Capture wheel CENTER",Center,CAPTURE},{"Capture wheel RIGHT",Right,CAPTURE},{"Capture gas RELEASED",GasRest,CAPTURE},{"Capture gas PRESSED",GasFull,CAPTURE},{"Capture brake RELEASED",BrakeRest,CAPTURE},{"Capture brake PRESSED",BrakeFull,CAPTURE},{"Capture clutch RELEASED",ClutchRest,CAPTURE},{"Capture clutch PRESSED",ClutchFull,CAPTURE},{"Save calibration", -1,SAVE},{"Back", -1,BACK}};
const Row ffbRows[]={{"",FfbEnable,0},{"Confirm driver FFB ON",-1,FFBVERIFY},{"Clear driver confirmation",-1,FFBCLEAR},{"",FfbSim,0},{"",FfbMaster,0},{"",FfbSAT,0},{"Tyre & steering geometry",-1,9},{"Damping & resistance",-1,11},{"Signal & motor tuning",-1,12},{"Surface & vibration",-1,13},{"Legacy speed profiles",-1,7},{"Back",-1,BACK}};
const Row ffbAdvancedRows[]={{"",FfbDampLow,0},{"",FfbDampMid,0},{"",FfbDampHigh,0},{"",FfbSatLow,0},{"",FfbSatMid,0},{"",FfbSatHigh,0},{"",FfbMin,0},{"Back to Force feedback",-1,BACK}};
const Row damperRows[]={{"",FfbCenterStability,0},{"",FfbCenterWindow,0},{"",FfbCenterDamp,0},{"",FfbDyn,0},{"",FfbMinDamp,0},{"",FfbStatic,0},{"",FfbFriction,0},{"",FfbInertia,0},{"",FfbDriftRelief,0},{"",FfbPark,0},{"Back to Force feedback",-1,BACK}};
const Row signalRows[]={{"",FfbSmooth,0},{"",FfbResponse,0},{"",FfbSimMin,0},{"",FfbSpeedSens,0},{"",FfbFx,0},{"",FfbSlew,0},{"",FfbSoftLock,0},{"",FfbMotorLimit,0},{"",FfbMultiplier,0},{"",FfbInvert,0},{"Reset sim tuning only",-1,SIMRESET},{"Back to Force feedback",-1,BACK}};
const Row effectRows[]={{"",FfbRoad,0},{"",RoadEnhanced,0},{"",RoadBumpGain,0},{"",RoadTextureGain,0},{"",FfbCurbs,0},{"",FfbSlip,0},{"",FfbAbs,0},{"",FfbBrake,0},{"",FfbImpact,0},{"",FfbEngine,0},{"Back to Force feedback",-1,BACK}};
constexpr int BIND_BASE=200;
const Row transmissionRows[]={{"",TransMode,0},{"",TransWrites,0},{"",AutoPSlot,0},{"",AutoDSlot,0},{"",AutoRSlot,0},{"",AutoNSlot,0},{"",AutoSSlot,0},{"",AutoMSlot,0},{"",SportBias,0},{"",CoastAssist,0},{"",ClutchBite,0},{"",ClutchWidth,0},{"",ClutchCouplingCurve,0},{"",ClutchTorqueAssist,0},{"",StallEnable,0},{"",AutoSwitch,0},{"",AutoEngineStart,0},{"",RevAudio,0},{"Back",-1,BACK}};
const Row mappingRows[]={{"Cycle driving mode",-1,BIND_BASE+udimap::ModeNext},{"Emergency OFF",-1,BIND_BASE+udimap::Emergency},{"Toggle UDI menu",-1,BIND_BASE+udimap::MenuToggle},{"Handbrake (hold)",-1,BIND_BASE+udimap::Handbrake},{"Horn (hold)",-1,BIND_BASE+udimap::Horn},{"Engine start / stop",-1,BIND_BASE+udimap::EngineToggle},{"Left indicator",-1,BIND_BASE+udimap::SignalLeft},{"Right indicator",-1,BIND_BASE+udimap::SignalRight},{"Hazard lights",-1,BIND_BASE+udimap::Hazards},{"Headlights (cycle)",-1,BIND_BASE+udimap::Headlights},{"High beam toggle",-1,BIND_BASE+udimap::HighBeam},{"Interior light",-1,BIND_BASE+udimap::InteriorLight},{"Wheel control ON/OFF",-1,BIND_BASE+udimap::ToggleControl},{"Look left (hold)",-1,BIND_BASE+udimap::LookLeft},{"Look right (hold)",-1,BIND_BASE+udimap::LookRight},{"Look back (hold)",-1,BIND_BASE+udimap::LookBack},{"Paddle shift up (+)",-1,BIND_BASE+udimap::ShiftUp},{"Paddle shift down (-)",-1,BIND_BASE+udimap::ShiftDown},{"Back", -1,BACK}};
const Row tyreRows[]={{"",FfbTyre,0},{"",FfbCaster,0},{"",FfbAssist,0},{"",FfbWheelbase,0},{"",FfbFallbackLock,0},{"",DriftAdaptive,0},{"",DriftFallbackDeg,0},{"",DriftGuardGain,0},{"",FfbPeak,0},{"",FfbUnder,0},{"",FfbOver,0},{"",FfbProgress,0},{"Back to Force feedback",-1,BACK}};
const Row cabinRows[]={{"",CabEnable,0},{"",CabAuto,0},{"",CabPositionMode,0},{"",CabFovEnable,0},{"",CabFov,0},{"",CabHeight,0},{"",CabDistance,0},{"",CabTilt,0},{"",CabHide,0},{"",MouseEnable,0},{"",MouseGain,0},{"",MouseReturnDelay,0},{"",MouseInvertY,0},{"Reset seat / FOV",-1,CABRESET},{"",PhysicalDegrees,0},{"",VisualDiag,0},{"Back",-1,BACK}};
const Row headRows[]={{"",HeadEnable,0},{"Activation shortcut",-1,SHORTHEAD},{"",HeadScope,0},{"",HeadRotation,0},{"",HeadTranslation,0},{"",HeadSmoothing,0},{"",NativeHeadSmooth,0},{"",NativeHeadResponse,0},{"",NativeHeadPrediction,0},{"",HeadInvertYaw,0},{"",HeadInvertPitch,0},{"",HeadInvertRoll,0},{"",HeadInvertX,0},{"",HeadInvertY,0},{"",HeadInvertZ,0},{"Back",-1,BACK}};
const Row handlingRows[]={{"",HandlingEnable,0},{"",HandlingBrake,0},{"",HandlingBias,0},{"",HandlingLock,0},{"",HandlingGrip,0},{"",HandlingTraction,0},{"",HandlingLowSpeed,0},{"",HandlingEbd,0},{"Reset handling defaults",-1,HANDLINGRESET},{"Back",-1,BACK}};
const Row straightRows[]={{"",StraightEnable,0},{"",StraightStrength,0},{"",StraightCap,0},{"Back to Steering",-1,BACK}};
const Row hudRows[]={{"",Hud,0},{"",HudMode,0},{"",HudGear,0},{"",HudSpeed,0},{"",HudRpm,0},{"",HudFfb,0},{"",HudStatus,0},{"",HudX,0},{"",HudY,0},{"",HudScale,0},{"",HudOpacity,0},{"Restore HUD defaults",-1,HUDRESET},{"Back",-1,BACK}};
const Row shortcutRows[]={{"Open / close menu",-1,SHORTMENU},{"Toggle head tracking",-1,SHORTHEAD},{"Restore default shortcuts",-1,SHORTRESET},{"Back",-1,BACK}};
const Row profileRows[]={{"",PhysicalDegrees,0},{"Car rotation (deg)",EffectiveDegrees,0},{"",MotoDegrees,0},{"",BoatDegrees,0},{"",MotoFfb,0},{"",BoatFfb,0},{"Back",-1,BACK}};
const Row backRows[]={{"Back", -1,BACK}};
struct Page{const char* title;const Row* rows;int n;};
const Page pages[]={{"Control center",mainRows,_countof(mainRows)},{"Steering tuning",steerRows,_countof(steerRows)},{"Pedal tuning",pedalRows,_countof(pedalRows)},{"Axis calibration",calRows,_countof(calRows)},{"Transmission & clutch",transmissionRows,_countof(transmissionRows)},{"Force feedback & assists",ffbRows,_countof(ffbRows)},{"Live diagnostics",backRows,1},{"FFB speed response",ffbAdvancedRows,_countof(ffbAdvancedRows)},{"Controls / button mapping",mappingRows,_countof(mappingRows)},{"Tyre force behavior",tyreRows,_countof(tyreRows)},{"Cockpit camera / wheel",cabinRows,_countof(cabinRows)},{"Damping & resistance",damperRows,_countof(damperRows)},{"Signal & motor tuning",signalRows,_countof(signalRows)},{"Surface & vibration",effectRows,_countof(effectRows)},{"Realistic handling",handlingRows,_countof(handlingRows)},{"Straight-line stability",straightRows,_countof(straightRows)},{"Head tracking",headRows,_countof(headRows)},{"Driving HUD",hudRows,_countof(hudRows)},{"Keyboard shortcuts",shortcutRows,_countof(shortcutRows)},{"Vehicle profiles",profileRows,_countof(profileRows)}};
udi26::Chord menuShortcut=udi26::defaultMenu,headShortcut=udi26::defaultHead;
int shortcutCapture=-1;
char shortcutStatus[120]="Enter to learn a shortcut.";
bool shortcutMapped(int key){for(const auto& b:mapper.binding)if(b.vk==key)return true;return false;}
udi26::Chord readShortcut(const wchar_t* name,udi26::Chord fallback){
    wchar_t v[48]{};GetPrivateProfileStringW(L"shortcuts",name,L"",v,_countof(v),tunePath);
    int k=0,m=0;wchar_t extra=0;
    if(swscanf_s(v,L"%d:%d%c",&k,&m,&extra,1)==2){udi26::Chord c{k,m};if(udi26::valid(c))return c;}
    return fallback;
}
void loadShortcuts(){
    menuShortcut=readShortcut(L"menu",udi26::defaultMenu);headShortcut=readShortcut(L"head",udi26::defaultHead);
    if(shortcutMapped(menuShortcut.key))menuShortcut=udi26::defaultMenu;
    if(shortcutMapped(headShortcut.key)||headShortcut.key==menuShortcut.key)headShortcut=udi26::defaultHead;
    if(headShortcut.key==menuShortcut.key)menuShortcut=udi26::defaultMenu;
}
int claimChord(udi26::Chord c,const char* purpose){
    int keys[4],n=0;if(c.mods&udi26::Ctrl)keys[n++]=VK_CONTROL;if(c.mods&udi26::Alt)keys[n++]=VK_MENU;if(c.mods&udi26::Shift)keys[n++]=VK_SHIFT;keys[n++]=c.key;
    return inputClaim(self,"GTA 6 UDI Wheel Mod",keys,n,purpose);
}
void refreshShortcutClaims(){
    if(claimMenu)inputRelease(claimMenu);if(claimHead)inputRelease(claimHead);
    claimMenu=claimChord(menuShortcut,"Wheel menu");claimHead=claimChord(headShortcut,"Head tracking toggle");
}
bool saveShortcut(int which,udi26::Chord c){
    wchar_t b[32];swprintf_s(b,L"%d:%d",c.key,c.mods);
    if(!WritePrivateProfileStringW(L"shortcuts",which?L"head":L"menu",b,tunePath))return false;
    (which?headShortcut:menuShortcut)=c;return true;
}
void captureShortcut(udi26::Chord c){
    if(!udi26::valid(c)){strcpy_s(shortcutStatus,"Reserved or invalid combination. Try another.");return;}
    if(c.key==(shortcutCapture?menuShortcut:headShortcut).key||shortcutMapped(c.key)){
        strcpy_s(shortcutStatus,"Key used by another UDI control. Try another.");return;}
    if(!saveShortcut(shortcutCapture,c)){strcpy_s(shortcutStatus,"Could not save shortcut.");return;}
    refreshShortcutClaims();shortcutCapture=-1;strcpy_s(shortcutStatus,"Shortcut saved.");
}
bool persistRegular(int id){
    if(profileSetting(id))return true; // own model is already saved by saveCabProfile
    if(tuningStore.set(size_t(id),s[id].key,val(id))){
        if(id==HeadEnable)modLog(val(HeadEnable)?"UDI autosave: Head Tracking ON":"UDI autosave: Head Tracking OFF");
        return true;
    }
    say("Settings not saved yet - retrying automatically");return false;
}
void persistenceTick(uint64_t now){
    static uint64_t next=0;if(now<next)return;next=now+1000;
    if(tuningStore.pending()&&tuningStore.flush())modLog("UDI autosave: pending settings saved");
}
void resetReaderBridge32(){closeBridge();if(rawShared)UnmapViewOfFile(rawShared);if(rawMapping)CloseHandle(rawMapping);rawShared=nullptr;rawMapping=nullptr;mappingRetry=0;readerRetry32=0;rawOK=false;}
void stopSetup32(){if(setup32.active){setup32.cancel();resetReaderBridge32();}}
void beginSetup32(){
    if(!supported){say("Hardware setup unavailable on unsupported build");return;}
    if(driver&&speed>.8f){say("Stop vehicle before hardware setup");return;}
    if(!saveSettings()){say("Cannot save current settings; fix calibration first");return;}
    off("OFF - stopped by user (hardware setup)");
    resetReaderBridge32();
    if(setup32.begin())modLog("UDI in-game hardware setup started; driving and FFB released");
    else say("Could not start hardware setup");
}
uint64_t verifyUntil33=0;GUID verifyWheel33{};
bool ffbGateReady33(ffbgate33::Notice& n){
    if(!fg||!armed||!rawOK||!driver||!val(FfbEnable))return false;
    wchar_t t[80]{};GUID g{};
    GetPrivateProfileStringW(L"devices",L"wheel_guid",L"",t,_countof(t),udipath31::hardware);
    return SUCCEEDED(CLSIDFromString(t,&g))&&!IsEqualGUID(g,GUID_NULL)&&ffbgate33::read(n,GetTickCount64(),GetCurrentProcessId(),writer,g);
}
void confirmDriver33(){
    if(!menu||!fg||!armed||!driver||!rawOK||!val(FfbEnable)||!std::isfinite(speed)||fabsf(speed)>.35f){verifyUntil33=0;say("Stop in vehicle with wheel control and FFB ON");return;}
    ffbgate33::Notice n{};if(!ffbGateReady33(n)){verifyUntil33=0;say("No current conflicting driver warning. Check wheel driver.");return;}
    uint64_t now=GetTickCount64();
    if(!verifyUntil33||now>verifyUntil33||!IsEqualGUID(verifyWheel33,n.wheel)){
        verifyUntil33=now+20000;verifyWheel33=n.wheel;say("Verify FFB ON in wheel driver; Enter again only if ON.");return;
    }
    verifyUntil33=0;off("OFF - stopped by user (FFB confirmation)");
    if(!tuningStore.flush()){say("Cannot save confirmation; settings file error.");return;}
    s[FfbVerified].value=0;
    if(!udiPersist28::writeInt(tunePath,s[FfbVerified].key,0)){say("Cannot save confirmation; settings file error.");return;}
    wchar_t guid[80]{};
    if(!StringFromGUID2(n.wheel,guid,_countof(guid))||
       !WritePrivateProfileStringW(L"devices",L"ffb_verified_guid",guid,udipath31::hardware)||
       !udiPersist28::writeInt(tunePath,s[FfbVerified].key,1)){
        WritePrivateProfileStringW(L"devices",L"ffb_verified_guid",L"",udipath31::hardware);
        say("Confirmation not saved; FFB remains unconfirmed.");return;
    }
    s[FfbVerified].value=1;say("Wheel driver confirmation saved. Select START to resume.");
}
void clearDriver33(){
    verifyUntil33=0;if(!fg||(driver&&(!std::isfinite(speed)||fabsf(speed)>.35f))){say("Stop before clearing driver confirmation.");return;}
    off("OFF - stopped by user (clear FFB confirmation)");
    if(!tuningStore.flush()){say("Cannot save confirmation; settings file error.");return;}
    s[FfbVerified].value=0;bool ok=udiPersist28::writeInt(tunePath,s[FfbVerified].key,0);
    ok=WritePrivateProfileStringW(L"devices",L"ffb_verified_guid",L"",udipath31::hardware)&&ok;
    say(ok?"Driver confirmation cleared. Select START.":"Could not clear confirmation on disk; check file access.");
}
void closeMenu(){verifyUntil33=0;stopSetup32();shortcutCapture=-1;mapper.cancel();if(owner){inputOwnerPop(owner);owner=0;}menu=false;
    if((calibrationDirty||tuningStore.pending())&&!saveSettings())say("Settings not saved - check calibration or file access");
}
void openMenu(){
    page=selection=0;owner=inputOwnerPush(self,"GTA 6 UDI Wheel Mod",VH_BLOCK_KEYBOARD|VH_BLOCK_PAD_NAV);menu=owner!=0;
    if(menu){modLog(armed?"UDI live tuning: menu opened, driving remains active":"UDI tuning: menu opened");if(!hardwareConfigured32)beginSetup32();}
}
bool selectorSetting(int i){return i==AutoPSlot||i==AutoDSlot||i==AutoRSlot||i==AutoNSlot||i==AutoSSlot||i==AutoMSlot;}
void tuningChanged(int i,int previous){
    if(previous==val(i))return;
    if(profileSetting(i)){
        if(!saveCabProfile()){s[i].value=previous;say("Enter a vehicle to save its cockpit profile");return;}
    }
    if(selectorSetting(i)&&!uditrans::slotsOK(transConfig())){
        s[i].value=previous;say("Slot already assigned - move other selector first");return;
    }
    if(i==DirectMode||i==ExclusiveMode||i==Continuity){
        exclusive::clear();
        if(armed&&exclusiveMode())armedControl=controlCandidate;
    }
    if(i==DirectMode||i==ExclusiveMode||i==Continuity||i==StraightEnable||i==StraightStrength||i==StraightCap)resetStraightLine();
    
    if(!profileSetting(i))persistRegular(i);
    char b[180];snprintf(b,sizeof b,"UDI live tuning: %s %d -> %d | %.1f km/h",s[i].label,previous,val(i),speed*3.6f);modLog(b);
}
void action(int a,int index){
    if(a>=1&&a<int(_countof(pages))){verifyUntil33=0;page=a;selection=0;shortcutCapture=-1;mapper.cancel();return;}
    if(a>=BIND_BASE&&a<BIND_BASE+udimap::Count){mapper.begin(a-BIND_BASE,GetTickCount64());return;}
    int previous[Count];for(int i=0;i<Count;++i)previous[i]=val(i);
    switch(a){
    case BACK:verifyUntil33=0;mapper.cancel();page=page==15?1:((page==7||page==9||(page>=11&&page<=13))?5:0);selection=0;break;
    case HWSETUP:beginSetup32();break;case FFBVERIFY:confirmDriver33();return;case FFBCLEAR:clearDriver33();return;case START:if(!hardwareConfigured32)beginSetup32();else start();break;
    case STOP:off("OFF - stopped by user");break;
    case SAVE:if(saveSettings()){say("Tuning saved");}else say("Cannot save - invalid calibration or file error");break;
    case CLOSE:closeMenu();break;
    case SHORTMENU:case SHORTHEAD:
      shortcutCapture=a==SHORTHEAD?1:0;mapper.cancel();strcpy_s(shortcutStatus,"Press key or Ctrl/Alt/Shift + key. Esc cancels.");break;
    case SHORTRESET:
      if(shortcutMapped(udi26::defaultMenu.key)||shortcutMapped(udi26::defaultHead.key)){strcpy_s(shortcutStatus,"Unbind U or H from Controls first.");break;}
      if(saveShortcut(0,udi26::defaultMenu)&&saveShortcut(1,udi26::defaultHead)){refreshShortcutClaims();strcpy_s(shortcutStatus,"Default shortcuts restored.");}
      else{refreshShortcutClaims();strcpy_s(shortcutStatus,"Could not save all defaults.");}break;
    case HUDRESET:
      {const int ids[]={Hud,HudMode,HudGear,HudSpeed,HudRpm,HudFfb,HudStatus,HudX,HudY,HudScale,HudOpacity};
       const int values[]={1,1,1,1,1,0,0,70,83,100,78};
       for(int i=0;i<int(_countof(ids));++i)s[ids[i]].value=values[i];say("HUD defaults restored");}break;
    case CABRESET:
      if(!driver||!road||!cabProfileModel||cabProfileModel!=vehicleModel){say("Enter a vehicle to reset its cockpit");break;}
      {int old[_countof(profileIds)];for(int k=0;k<_countof(profileIds);++k){old[k]=val(profileIds[k]);s[profileIds[k]].value=profileDefaults[k];}
      if(!saveCabProfile()){for(int k=0;k<_countof(profileIds);++k)s[profileIds[k]].value=old[k];say("Cockpit profile save failed");}
      else{say("Stock seat and FOV restored for this model");}}
      break;
    case HANDLINGRESET:
      s[HandlingEnable].value=1;s[HandlingBrake].value=90;s[HandlingBias].value=5;s[HandlingLock].value=85;
      s[HandlingGrip].value=100;s[HandlingTraction].value=0;s[HandlingLowSpeed].value=100;s[HandlingEbd].value=0;
      say("Realistic handling defaults restored");break;
    case SIMRESET:
      s[FfbSim].value=1;s[FfbTyre].value=85;s[FfbCaster].value=30;s[FfbAssist].value=35;s[FfbWheelbase].value=270;
      s[FfbDyn].value=40;s[FfbStatic].value=20;s[FfbMinDamp].value=0;s[FfbSpeedSens].value=60;s[FfbFriction].value=5;s[FfbInertia].value=0;
      s[FfbSmooth].value=18;s[FfbResponse].value=100;s[FfbFx].value=45;s[FfbSlew].value=500;s[FfbCurbs].value=8;s[FfbAbs].value=10;
      s[FfbSimMin].value=4;s[FfbSoftLock].value=35;s[FfbCenterStability].value=85;s[FfbCenterWindow].value=40;s[FfbCenterDamp].value=45;say("Simulation defaults restored; master / cap unchanged");break;
    case LINEAR:
      s[Dead].value=2;s[Anti].value=0;s[Gamma].value=100;s[Gain].value=100;
      s[EffectiveDegrees].value=s[PhysicalDegrees].value;s[SteerFilter].value=0;s[SpeedCenterGain].value=100;
      say("Linear input set; physical angle still needs verification");break;
    case CAPTURE:if(!rawOK){say("Connect reader before capture");break;}
      if(armed&&speed>.8f){say("Stop before capturing axis calibration");break;}
      if(index==Left||index==Center||index==Right)s[index].value=packet.wheel;
      else if(index==GasRest||index==GasFull)s[index].value=packet.gas;
      else if(index==BrakeRest||index==BrakeFull)s[index].value=packet.brake;
      else if(index==ClutchRest||index==ClutchFull)s[index].value=packet.clutch;
      calibrationDirty=true;say("Captured - verify endpoints before saving");break;
    default:if(index>=0&&s[index].hi==1){int old=val(index);s[index].value=1-old;tuningChanged(index,old);}break;
    }
    // Explicit reset actions save only the settings they actually changed.
    // No implicit persistence of runtime safety overrides or per-vehicle data.
    if(a==HUDRESET||a==HANDLINGRESET||a==SIMRESET||a==LINEAR)
        for(int i=0;i<Count;++i)if(previous[i]!=val(i))persistRegular(i);
}
void onKey(DWORD key,WORD,BYTE,BOOL,BOOL alt,BOOL wasDown,BOOL up){
    if(up||wasDown||!focus())return;
    const int mods=(keyIsDown(VK_CONTROL)||(GetAsyncKeyState(VK_CONTROL)&0x8000)?udi26::Ctrl:0)
      |(alt||keyIsDown(VK_MENU)||(GetAsyncKeyState(VK_MENU)&0x8000)?udi26::Alt:0)
      |(keyIsDown(VK_SHIFT)||(GetAsyncKeyState(VK_SHIFT)&0x8000)?udi26::Shift:0);
    const udi26::Chord chord{int(key),mods};
    if(key=='K'&&(mods&(udi26::Ctrl|udi26::Alt))==(udi26::Ctrl|udi26::Alt)){off("OFF - emergency stop");return;}
    if(setup32.active&&menu&&inputOwnerIsTop(owner)){
        if(udi26::same(chord,menuShortcut)||udi26::same(chord,udi26::recovery)){closeMenu();return;}
        if(key==VK_ESCAPE||key==VK_BACK){stopSetup32();say("Hardware setup cancelled - settings unchanged");return;}
        if(key=='S'){setup32.skip();return;}
        if(key==VK_RETURN){
            if(setup32.step==udisetup32::Review){
                if(setup32.save()){
                    stopSetup32();hardwareConfigured32=udisetup32::configured();selectedWheel34=udiname34::configured(udipath31::hardware);loadSettings();calibrationDirty=false;page=0;selection=1;say("Hardware saved - wait for reader, then START");modLog("UDI in-game hardware setup completed; configuration saved");}
            }else setup32.capture();
        }
        return;
    }
    if(menu&&inputOwnerIsTop(owner)&&shortcutCapture>=0){
        if(key==VK_ESCAPE||key==VK_BACK){shortcutCapture=-1;strcpy_s(shortcutStatus,"Capture cancelled.");}
        else if(!udi26::modifier(int(key)))captureShortcut(chord);
        return;
    }
    if(menu&&inputOwnerIsTop(owner)&&page==8&&mapper.capture>=0){
        if(key==VK_ESCAPE||key==VK_BACK)mapper.cancel();
        else if(int(key)==menuShortcut.key||int(key)==headShortcut.key||key==VK_F7||key=='U'||key=='K'){mapper.status="Reserved shortcut key; choose another";mapper.cancel();mapper.status="Reserved shortcut key; choose another";}
        else mapper.captureKey(int(key));return;
    }
    if(udi26::same(chord,menuShortcut)||udi26::same(chord,udi26::recovery)){if(menu)closeMenu();else openMenu();return;}
    if(udi26::same(chord,headShortcut)&&(!menu||inputOwnerIsTop(owner))){
        int prev=val(HeadEnable);s[HeadEnable].value=1-prev;tuningChanged(HeadEnable,prev);
        modLog(val(HeadEnable)?"UDI Head tracking shortcut: ON":"UDI Head tracking shortcut: OFF");return;
    }
    // F7 remains the launcher shortcut.
    if(key==VK_F7&&!menu)cabF7.store(true,std::memory_order_release);
    if(!menu||!inputOwnerIsTop(owner))return;
    const auto& p=pages[page];
    if(page==8&&key==VK_DELETE&&selection<udimap::Count){mapper.clear(selection);return;}
    if(key==VK_UP)selection=(selection+p.n-1)%p.n;
    else if(key==VK_DOWN)selection=(selection+1)%p.n;
    else if(key==VK_BACK||key==VK_ESCAPE){if(page){page=page==15?1:((page==7||page==9||(page>=11&&page<=13))?5:0);selection=0;}else closeMenu();}
    else if(key==VK_RETURN){auto r=p.rows[selection];action(r.action,r.setting);}
    else if(key==VK_LEFT||key==VK_RIGHT){auto r=p.rows[selection];if(r.setting>=0&&r.action!=CAPTURE){auto& t=s[r.setting];int previous=t.value;
        const int direction=key==VK_RIGHT?1:-1;
        t.value=std::clamp(t.value+direction*t.step,t.lo,t.hi);
        if(selectorSetting(r.setting)){
            while(t.value!=previous&&!uditrans::slotsOK(transConfig())){
                int next=std::clamp(t.value+direction*t.step,t.lo,t.hi);
                if(next==t.value){t.value=previous;break;}t.value=next;
            }
        }
        tuningChanged(r.setting,previous);}}
}
void handlingUi(float x,float y);
void drawDrivingHud(bool preview){
    const bool header=val(HudMode)||val(HudGear),numbers=val(HudSpeed)||val(HudRpm);
    const bool statusRow=val(HudStatus)||pending||(preview&&!val(Hud))||engineOff;
    const bool ffbRow=val(HudFfb)!=0;
    int rows=int(header)+int(numbers)+int(statusRow)+int(ffbRow);
    if(!rows)return;
    const float z=val(HudScale)*.01f;
    const float w=.198f*z,h=(.016f+(header?.032f:0)+(numbers?.024f:0)+(statusRow?.022f:0)+(ffbRow?.020f:0))*z;
    const float x=std::clamp(val(HudX)*.01f,.006f,.994f-w),y=std::clamp(val(HudY)*.01f,.006f,.994f-h);
    const uint32_t bg=0x09090900u|uint32_t(val(HudOpacity)*255/100);
    rect(x,y,w,h,bg);rect(x,y,.0028f*z,h,accent);
    float yy=y+.007f*z;const float left=x+.010f*z,right=x+w-.010f*z;
    const int mode=val(TransMode);char b[96],gear[16];
    if(header){
        if(val(HudMode))label(moto()?(transProbeOK?(mode==uditrans::HPattern?"MOTO MANUAL":mode==uditrans::Real?"MOTO REAL AUTO":"MOTO SIMPLE AUTO"):"MOTO STOCK"):boat()?"BOAT":mode==uditrans::HPattern?"MANUAL":mode==uditrans::Real?"REAL AUTO":"SIMPLE AUTO",left,yy+.005f*z,.014f*z,muted);
        if(val(HudGear)){
            if(boat())strcpy_s(gear,"--");else if(moto()&&!transProbeOK)strcpy_s(gear,"--");else udi26::gearText(gear,sizeof gear,mode,transProbeOK,armed&&transApplied,transCommand,transProbeOK?transView.logical(transView.now):99);
            label(gear,val(HudMode)?right:left,yy,.023f*z,accent,val(HudMode)?2:0);
        }
        yy+=.032f*z;
    }
    if(numbers){
        if(val(HudSpeed)){if(driver&&supportedVehicle())snprintf(b,sizeof b,"%.0f km/h",speed*3.6f);else strcpy_s(b,"-- km/h");label(b,left,yy,.017f*z,white);}
        if(val(HudRpm)){if(driver&&supportedVehicle()&&rpm>=0)snprintf(b,sizeof b,"%.0f rpm",double(rpm));else strcpy_s(b,"-- rpm");
          label(b,val(HudSpeed)?right:left,yy,.015f*z,white,val(HudSpeed)?2:0);}
        yy+=.024f*z;
    }
    if(statusRow){label(pending?"PAUSED | wheel enabled":engineOff?"ENGINE OFF":preview&&!val(Hud)?"HUD OFF | preview":armed?"WHEEL ON":"WHEEL OFF",left,yy,.012f*z,armed?accent:warn);yy+=.022f*z;}
    if(ffbRow){
        bool clip=liveFfbValid&&liveClipAt&&GetTickCount64()-liveClipAt<450;
        if(liveFfbValid)snprintf(b,sizeof b,"FFB %.0f%%%s",100.f*std::abs(liveFfbStatus.output),clip?" CLIP":"");else strcpy_s(b,"FFB --");
        label(b,left,yy,.012f*z,clip?warn:accent);
        rect(right-.060f*z,yy+.005f*z,.060f*z,.005f*z,0x333333FF);
        if(liveFfbValid&&liveFfbStatus.limit>.001f)rect(right-.060f*z,yy+.005f*z,.060f*z*ffb::u(std::abs(liveFfbStatus.output)/liveFfbStatus.limit),.005f*z,clip?warn:accent);
    }
}
void setupUi32(float x,float y,float w){
    rect(x,y,w,.71f,0x0B0B0BF4);rect(x,y,w,.007f,accent);
    label("GTA 6 UDI Wheel Mod",x+.012f,y+.018f,.026f,accent);
    label("v0.9.1 / HARDWARE SETUP",x+.012f,y+.057f,.014f,accent);
    char b[180]{};snprintf(b,sizeof b,"Step %d / %d",std::max(1,setup32.step),int(udisetup32::Review));label(b,x+.012f,y+.105f,.016f,muted);
    label(setup32.prompt(),x+.012f,y+.154f,.017f,white);
    if(setup32.gearNumber()){if(setup32.gearNumber()<0)strcpy_s(b,"GEAR: REVERSE");else snprintf(b,sizeof b,"GEAR: %d",setup32.gearNumber());label(b,x+.012f,y+.200f,.022f,accent);}
    rect(x+.012f,y+.255f,w-.024f,.010f,0x333333FF);rect(x+.012f,y+.255f,(w-.024f)*float(setup32.step)/float(udisetup32::Review),.010f,accent);
    label(setup32.status,x+.012f,y+.283f,.013f,warn);
    snprintf(b,sizeof b,"Wheel: %.45s",setup32.name(setup32.turn.device));label(b,x+.012f,y+.333f,.014f,white);
    snprintf(b,sizeof b,"Pedals: %.45s",setup32.name(setup32.accelerator.device));label(b,x+.012f,y+.368f,.014f,white);
    snprintf(b,sizeof b,"Shifter: %.45s",setup32.name(setup32.shifter));label(b,x+.012f,y+.403f,.014f,white);
    snprintf(b,sizeof b,"Devices: %u | live axes: %u",(unsigned)setup32.units.size(),(unsigned)setup32.axes.size());label(b,x+.012f,y+.443f,.014f,setup32.ready?accent:warn);
    label("Move only the requested control. Hold it, then Enter.",x+.012f,y+.506f,.013f,muted);
    label("Press S to skip optional clutch / gear / shifter.",x+.012f,y+.540f,.013f,muted);
    label("Driving and force feedback disabled during setup.",x+.012f,y+.596f,.013f,warn);
    label("Enter: capture / save | S: skip | Esc: cancel",x+.012f,y+.678f,.013f,accent);
}
void ui(){
    float x=.045f,y=.12f,w=.31f;if(menu&&setup32.active&&inputOwnerIsTop(owner)){setupUi32(x,y,w);return;}
    if(menu&&inputOwnerIsTop(owner)){
      const auto& p=pages[page];
      rect(x,y,w,.71f,0x0B0B0BF4);rect(x,y,w,.007f,accent);
      label("GTA 6 UDI Wheel Mod",x+.012f,y+.018f,.026f,accent);
      label(armed?"v0.9.1  /  LIVE TUNING":"v0.9.1  /  CONTROL CENTER",x+.012f,y+.057f,.014f,accent);
      label(p.title,x+.012f,y+.087f,.022f);
      label(status,x+.012f,y+.122f,.016f,armed?accent:warn);
      label(bridgeStatus,x+.012f,y+.150f,.015f,rawOK?accent:warn);
      float rY=y+.190f;
      int visible=(page==10||page==16)?8:(page==8||page==4||page==7||page==0||page==5||page==9||page==1||page>=11)?9:p.n;int firstRow=std::clamp(selection-visible+1,0,std::max(0,p.n-visible));
      for(int i=firstRow;i<std::min(p.n,firstRow+visible);++i){const auto& r=p.rows[i];float yy=rY+(i-firstRow)*((page==4||page==7||page==8||page==5||page==9||page==1||page>=11)?.026f:.030f);
          if(i==selection){rect(x+.006f,yy-.003f,w-.012f,.028f,0x3B3104FF);rect(x+.006f,yy-.003f,.003f,.028f,accent);}
          label(r.label[0]?r.label:s[r.setting].label,x+.012f,yy,.018f,i==selection?white:muted);
          if(r.setting>=0){char v[32];auto& t=s[r.setting];
              if(r.setting==TransMode)strcpy_s(v,uditrans::modeName(t.value));else if(r.setting==HeadScope)strcpy_s(v,t.value?"ALL FIRST PERSON":"COCKPIT ONLY");else if(r.setting==CabPositionMode)strcpy_s(v,t.value?"ATTACHED":"CONTINUOUS");else if(t.hi==1)strcpy_s(v,t.value?"ON":"OFF");else if(r.setting==Dead)snprintf(v,sizeof(v),"%.1f%%",t.value/10.f);else snprintf(v,sizeof(v),"%d",t.value);
              label(v,x+w-.015f,yy,(r.setting==TransMode||r.setting==HeadScope||r.setting==CabPositionMode)?.014f:.018f,white,2);}
          if(r.action==SHORTMENU||r.action==SHORTHEAD){char key[48];udi26::describe(r.action==SHORTMENU?menuShortcut:headShortcut,key,sizeof key);
            label(shortcutCapture==(r.action==SHORTHEAD?1:0)?"PRESS KEY":key,x+w-.015f,yy,.014f,accent,2);}
          if(page==8&&i<udimap::Count){char b[40];mapper.describe(i,b,sizeof b);label(b,x+w-.015f,yy,.014f,white,2);}
      }
      if(page==4){
        char b[112];snprintf(b,sizeof b,"Layout: %s | Vehicle: %s",udiBox::layoutOK?"verified":"unavailable",transProbeOK?"verified":"not verified");
        label(b,x+.012f,y+.438f,.014f,transProbeOK?accent:warn);
        snprintf(b,sizeof b,"Clutch pedal %.0f%% | grip %.0f / %.0f%%",clutch*100,transCommand.engagement*100,std::max(transView.clutchA,transView.clutchB)*100);
        label(b,x+.012f,y+.468f,.014f,muted);
        label(physicalRev091>=0?"Physical free rev: verified + brake":"Free rev: audio only unless stopped + brake",x+.012f,y+.498f,.014f,muted);
        label(val(RevAudio)?udiAudio27::status():"Rev audio experimental: stationary N only.",x+.012f,y+.525f,.014f,muted);
        }
      if(page==8){
        char b[100];snprintf(b,sizeof b,"Detected devices: %u | data %s",mapper.current.count,mapper.ready?"LIVE":"WAITING");
        label(b,x+.012f,y+.438f,.015f,mapper.ready?accent:warn);
        label(mapper.status,x+.012f,y+.468f,.014f,muted);
        label("Mode switching: available while driving.",x+.012f,y+.498f,.013f,muted);
        label("Enter: learn | Delete: unbind | Esc: cancel",x+.012f,y+.525f,.013f,muted);}
      if(page==9){
        label("Estimated lateral tyre force and pneumatic trail.",x+.012f,y+.418f,.013f,muted);
        label("Caster, power assist and estimated wheelbase.",x+.012f,y+.448f,.013f,muted);
        label("Peak slip / understeer affect aligning torque.",x+.012f,y+.478f,.013f,muted);
      }
      if(page==10){
        label(cockpit.stateName(),x+.012f,y+.455f,.014f,cockpit.status==4?accent:warn);
        label("EXPERIMENTAL: may distort image. OFF = stock.",x+.012f,y+.485f,.013f,muted);
        label("Mouse free look returns to live head pose.",x+.012f,y+.515f,.013f,muted);
        label(cockpit.visibility.api?(cockpit.visibility.hidden?"Character: HIDDEN":"Character: visible / stock"):"Character hide API unavailable",x+.012f,y+.545f,.012f,cockpit.visibility.hidden?accent:muted);
      }
      if(page==16){
        label(headTracker.status(),x+.012f,y+.455f,.014f,headTracker.state==2?accent:warn);
        char b[120];snprintf(b,sizeof b,"Yaw %+.1f | Pitch %+.1f | Roll %+.1f",headTracker.pose.yaw,headTracker.pose.pitch,headTracker.pose.roll);
        label(b,x+.012f,y+.485f,.013f,muted);
        snprintf(b,sizeof b,"X %+.1f | Y %+.1f | Z %+.1f cm",headTracker.pose.x*100.f,headTracker.pose.y*100.f,headTracker.pose.z*100.f);
        label(b,x+.012f,y+.515f,.013f,muted);
        label(shortcutCapture>=0?shortcutStatus:(cockpit.handle?"Scripted: all 6 axes":stockHead.status()),x+.012f,y+.545f,.012f,cockpit.handle||stockHead.state==2?accent:muted);
      }
      if(page==17){label("Live preview | arrows adjust position and size.",x+.012f,y+.458f,.013f,muted);label("Show only the indicators you want.",x+.012f,y+.488f,.013f,muted);}
      if(page==19){label("Driver range = hardware configuration",x+.012f,y+.400f,.014f,muted);label("Moto uses verified transmission; boat stock.",x+.012f,y+.427f,.013f,muted);label("Moto/Boat FFB: shared settings, adapted forces.",x+.012f,y+.454f,.013f,muted);}
      if(page==18){label(shortcutStatus,x+.012f,y+.438f,.013f,accent);label("Recovery: Ctrl+Shift+U | Emergency: Ctrl+Alt+K",x+.012f,y+.468f,.012f,muted);label("F7 stays reserved for the original camera.",x+.012f,y+.498f,.013f,muted);}
      if(page==5){
          static uint64_t nextGate=0;static bool gate=false;uint64_t now=GetTickCount64();
          if(now>=nextGate){ffbgate33::Notice n{};gate=ffbGateReady33(n);nextGate=now+200;}
          if(gate&&armed&&val(FfbEnable)){label("Driver reports conflicting FFB switch status.",x+.012f,y+.468f,.013f,warn);
            label("Check manufacturer panel: FFB must be ON.",x+.012f,y+.496f,.013f,muted);
            label(verifyUntil33&&now<=verifyUntil33?"Enter again ONLY if driver FFB is ON.":"Stop, select Confirm driver FFB ON.",x+.012f,y+.524f,.013f,warn);}
          else label("Simulation ON = physics inspired | OFF = Alpha13",x+.012f,y+.548f,.012f,muted);
      }
      if(page==11){label("Dynamic + static damper; friction and inertia.",x+.012f,y+.458f,.013f,muted);label("Reduce damping to speed up self-steering.",x+.012f,y+.488f,.013f,muted);}
      if(page==12){label("Gamma 100 = linear; smoothing adds latency.",x+.012f,y+.458f,.013f,muted);label("Start low: gain and motor cap are separate.",x+.012f,y+.488f,.013f,muted);}
      if(page==14)handlingUi(x,y);
      if(page==15)straightLineUi(x,y);
      if(page==13){label("Enhanced road uses front load and vertical motion.",x+.012f,y+.458f,.013f,muted);label("OFF restores Alpha18 road signal; other FFB unchanged.",x+.012f,y+.488f,.013f,muted);}
        if(page==7){
            label("Used with Simulation force model OFF.",x+.012f,y+.448f,.013f,muted);
            label("Motor cap: hardware nominal, start low.",x+.012f,y+.478f,.013f,muted);
            label("FFB activates when wheel control is ON.",x+.012f,y+.508f,.013f,muted);
        }
        if(page==6){char t[128];snprintf(t,sizeof(t),"Build: %u | API: %s | focus: %d",getGameVersion(),supported&&controlsAvailable?"OK":"NO",fg);label(t,x+.012f,y+.247f,.016f);
        snprintf(t,sizeof(t),"State 0x%08X | driver %d | road %d",state,driver,road);label(t,x+.012f,y+.275f,.016f);
        snprintf(t,sizeof(t),"Packet %llu | mask 0x%02X | raw %d",static_cast<unsigned long long>(packet.sample),packet.gearMask,packet.wheel);label(t,x+.012f,y+.303f,.016f);
        label(whyNot(),x+.012f,y+.335f,.016f,warn);
        snprintf(t,sizeof(t),"PAD read: steer %.2f / gas %.2f / brake %.2f",observedS,observedG,observedB);label(t,x+.012f,y+.365f,.016f);
        if(lastActionAt){
            if(lastWasDirect)snprintf(t,sizeof(t),"Direct steer sent: %d | pedals accepted: %d / %d",lastSteerSent,lastGasOK,lastBrakeOK);
            else snprintf(t,sizeof(t),"PAD steering accepted: %d | pedals: %d / %d",lastSteerOK,lastGasOK,lastBrakeOK);
        }else strcpy_s(t,"No native action sent yet");label(t,x+.012f,y+.395f,.016f);
        snprintf(t,sizeof(t),"Driver pedal API: %s | refused: %u",pedalApi?"available":"unavailable",pedalFaults);label(t,x+.012f,y+.425f,.016f, pedalApi?accent:warn);
        if(steerProbeOK&&steerLockOK)snprintf(t,sizeof(t),"Steer probe %.3f | lock %.3f rad",steerProbe,steerLock);else strcpy_s(t,"Steer angle probe unavailable");
        label(t,x+.012f,y+.455f,.016f,muted);
        snprintf(t,sizeof(t),"Mode: %s | hook: %s",steeringMode(),exclusiveApi?"ready":"unavailable");
        label(t,x+.012f,y+.485f,.015f,exclusiveApi?accent:warn);
        snprintf(t,sizeof(t),"Car: %s | replaced: %llu",controlCandidate?"confirmed":"unconfirmed",(unsigned long long)exclusive::overrides.load());
        label(t,x+.012f,y+.515f,.014f,muted);}
      float yy=y+.57f;
      meter("Steering",rawOK?steering:0,x+.012f,yy,true);
      meter("Accelerator",rawOK?gas:0,x+.012f,yy+.023f);
      meter("Brake",rawOK?brake:0,x+.012f,yy+.046f);
      meter("Clutch",rawOK?clutch:0,x+.012f,yy+.069f);
      char b[80];snprintf(b,sizeof(b),"H-pattern: %s  |  Clutch: %s",rawOK?gearName(physicalGear):"--",rawOK&&clutch>=val(ClutchThreshold)/100.f?"PRESSED":"RELEASED");
      label(b,x+.012f,y+.666f,.014f,rawOK?accent:muted);
      char shortcut[48],footer[120];udi26::describe(menuShortcut,shortcut,sizeof shortcut);snprintf(footer,sizeof footer,"Arrows / Enter / Back | %s menu | Ctrl+Alt+K OFF",shortcut);label(footer,x+.012f,y+.689f,.012f,muted);
    }
    if((menu&&page==17&&inputOwnerIsTop(owner))||(!menu&&val(Hud)&&(pending||armed)))drawDrivingHud(menu);
}
// Independent read-only physics -> motor command channel. Alpha5 steering unchanged.
HANDLE ffbFile=INVALID_HANDLE_VALUE;
FILE* ffbLog=nullptr;
uint64_t ffbSeq=0,ffbLast=0,ffbRetry=0,ffbPrevious=0,ffbFlush=0;
bool ffbLastActive=false,motionApi=false,impactApi=false;
ffb::Model forceModel;
udiroad::Model roadDetail19;
FILE* roadLog=nullptr;uint64_t roadLogFlush=0;
udiroad::Result roadResult19;
float roadLegacy19=0,roadVertical19=0;bool roadVerticalOK19=false;
FILE* indicatorLog=nullptr;
Entity cachedCar{};uint64_t massAt=0,radiusAt=0;
float cachedMass=0,cachedRadiusL=0,cachedRadiusR=0;
ffb::Gains ffbGains(){
            ffb::Gains g{val(FfbMaster)/100.f,val(FfbSAT)/100.f,val(FfbDampLow)/100.f,val(FfbDampHigh)/100.f,
                val(FfbRoad)/100.f,val(FfbSlip)/100.f,val(FfbImpact)/100.f,val(FfbEngine)/100.f,val(FfbBrake)/100.f,val(FfbMin)/100.f,val(FfbPark)/100.f,val(FfbDampMid)/100.f,val(FfbSatLow)/100.f,val(FfbSatMid)/100.f,val(FfbSatHigh)/100.f,val(FfbProgress)/100.f,val(FfbUnder)/100.f,val(FfbOver)/100.f,float(val(FfbPeak)),val(FfbDriftRelief)/100.f};
            g.simulation=val(FfbSim)!=0;g.tyre=val(FfbTyre)/100.f;g.caster=val(FfbCaster)/100.f;g.assist=val(FfbAssist)/100.f;g.wheelbase=val(FfbWheelbase)*.01f;
            g.dynamicDamp=val(FfbDyn)/100.f;g.staticDamp=val(FfbStatic)/100.f;g.minDamp=val(FfbMinDamp)/100.f;g.speedSens=val(FfbSpeedSens)/100.f;
            g.friction=val(FfbFriction)/100.f;g.inertia=val(FfbInertia)/100.f;g.smoothMs=float(val(FfbSmooth));g.responseGamma=val(FfbResponse)/100.f;
            g.fxGain=val(FfbFx)/100.f;g.slew=val(FfbSlew)/100.f;g.curbs=val(FfbCurbs)/100.f;g.absGain=val(FfbAbs)/100.f;g.simMin=val(FfbSimMin)/100.f;g.softLock=val(FfbSoftLock)/100.f;
            g.physicalRange=float(val(PhysicalDegrees));g.effectiveRange=float(activeDegrees());
            g.centerStability=val(FfbCenterStability)/100.f;g.centerWindowDeg=float(val(FfbCenterWindow));g.centerDamp=val(FfbCenterDamp)/100.f;
    return g;
}
ffb::Model motoModel30;udi30::Surface surface30;int forceSource30=0;
udi091::Geometry geometry091;udi091::DriftResult drift091;
void ffbStep(uint64_t now){
    if(ffbFile==INVALID_HANDLE_VALUE&&now>=ffbRetry){ffbFile=ffb::open(true);ffbRetry=now+350;}
    if(ffbFile==INVALID_HANDLE_VALUE)return;
    // A missing handling lock must not disable verified physics/motor output.
    // Approximate lock is configurable, never treated as a measured value.
    const bool requested=armed&&val(FfbEnable)&&rawOK&&driver&&supportedVehicle()&&(!road||exclusiveMode())&&steerSent&&udi30::lease(packet.tickMs,GetTickCount64())>0;
    ffb::Packet p{};p.gamePid=GetCurrentProcessId();p.readerPid=writer;p.invert=val(FfbInvert);p.reserved=val(FfbVerified);p.motorLimit=val(FfbMotorLimit)/100.f;
    ffb::Input i{};i.speed=speed;i.steer=steering;i.lock=steerLockOK?steerLock:val(FfbFallbackLock)*.01745329252f;i.gas=gas;i.brake=brake;i.rpm=float(rpm);
    i.motionToPhysical=val(Invert)?-1.f:1.f;
    i.physical=rawOK&&calibValid()?curves::steer(packet.wheel,val(Left),val(Center),val(Right),0,0,1,1,false):0;
    drift091={};int geometrySource091=0;
    bool physics=false;int count=0;bool massOK=false,radiusOK=false,massCache=false,radiusCache=false;bool parkOnly=false;
    roadResult19={};roadLegacy19=0;roadVertical19=0;roadVerticalOK19=false;
    float rawRadiusL=0,rawRadiusR=0;
    if(car!=cachedCar||!driver||!supportedVehicle()){forceModel.reset();motoModel30.reset();surface30.reset();geometry091.reset();forceSource30=0;roadDetail19.reset();ffbPrevious=0;cachedCar=car;massAt=radiusAt=0;cachedMass=cachedRadiusL=cachedRadiusR=0;}
    int source=0;
    if(requested&&road){
        VhWheel wheels[8]{};count=vehicleWheels(car,wheels,8);
        float mass=0,grip=1;
        massOK=vehicleHandlingGet(car,VH_HANDLING_MASS,&mass)&&std::isfinite(mass)&&mass>=200&&mass<=30000;
        if(massOK){cachedMass=mass;massAt=now;}
        else if(massAt&&now-massAt<=2000){mass=cachedMass;massCache=true;}
        vehicleHandlingGet(car,VH_HANDLING_GRIP,&grip);
        if(count>=4&&count<=8){
            rawRadiusL=wheels[0].radius;rawRadiusR=wheels[1].radius;
            radiusOK=std::isfinite(rawRadiusL)&&std::isfinite(rawRadiusR)&&rawRadiusL>.1f&&rawRadiusL<1.5f&&rawRadiusR>.1f&&rawRadiusR<1.5f;
            if(radiusOK){cachedRadiusL=rawRadiusL;cachedRadiusR=rawRadiusR;radiusAt=now;}
            else if(radiusAt&&(now-radiusAt<=2000||speed<.25f))radiusCache=true;
            i.mass=mass;i.grip=grip;i.loadL=wheels[0].load;i.loadR=wheels[1].load;
            if(radiusOK||radiusCache){i.rollingL=wheels[0].rotationSpeed*cachedRadiusL;i.rollingR=wheels[1].rotationSpeed*cachedRadiusR;}
        }
        parkOnly=count>=4&&count<=8&&speed<.25f&&!radiusOK&&!radiusCache&&(massOK||massCache);
        if(count>=4&&count<=8&&(massOK||massCache)&&(radiusOK||radiusCache||parkOnly)){
            if(motionApi){
                const Vector3 vel=vh::invoke<Vector3>(0x95BE623A0D24F67Eull,car,FALSE);
                const Vector3 fwd=ENTITY::GET_ENTITY_FORWARD_VECTOR(car);
                roadVerticalOK19=std::isfinite(vel.z)&&std::abs(vel.z)<35.f;
                roadVertical19=roadVerticalOK19?vel.z:0.f;
                float norm2=fwd.x*fwd.x+fwd.y*fwd.y,ground2=vel.x*vel.x+vel.y*vel.y;
                float speedBound=i.speed+1.5f;
                if(std::isfinite(norm2)&&std::isfinite(ground2)&&norm2>.05f&&norm2<1.1f&&ground2<=speedBound*speedBound&&
                    (i.speed<2.f||ground2>.1f*i.speed*i.speed)){
                    float inv=1.f/std::sqrt(norm2);
                    i.forward=(vel.x*fwd.x+vel.y*fwd.y)*inv;i.side=(vel.x*fwd.y-vel.y*fwd.x)*inv;
                    i.heading=std::atan2(fwd.x,fwd.y);i.motionOK=i.headingOK=true;
                }
            }
            if(impactApi)i.contact=ENTITY::HAS_ENTITY_COLLIDED_WITH_ANYTHING(car)!=0;
            ffb::Gains g=ffbGains();
            float dt=ffbPrevious&&now>ffbPrevious?float(now-ffbPrevious)/1000.f:.016f;
            if(dt>.2f){forceModel.reset();roadDetail19.reset();dt=.016f;}
            i.lock=geometry091.step(steerLockOK,steerLock,val(DriftAdaptive)!=0,float(val(FfbFallbackLock)),float(val(DriftFallbackDeg)),i.motionOK,i.forward,i.side,i.speed,dt);
            geometrySource091=geometry091.source;
            physics=forceModel.update(i,g,dt,p);ffbPrevious=now;source=physics?1:0;
            // Keep the entire Alpha18 tyre/SAT/damping model and reader mix.
            // Only replace the road channel with additional load-driven detail.
            roadLegacy19=p.road;
            if(physics&&g.simulation&&!parkOnly){
                const udiroad::Input ri{i.speed,i.mass,i.loadL,i.loadR,roadVertical19,p.road,roadVerticalOK19};
                const udiroad::Config rc{val(RoadEnhanced)!=0,g.road,val(RoadBumpGain)*.01f,val(RoadTextureGain)*.01f};
                roadResult19=roadDetail19.step(ri,rc,dt);p.road=roadResult19.output;
            }else {roadDetail19.reset();roadResult19.output=p.road;}
            // Amplify the signal, not the physical motor ceiling.
            float mul=val(FfbMultiplier)/100.f;
            p.sat=ffb::clamp(p.sat*mul);p.counter=std::clamp(p.counter*mul,-.85f,.85f);
            if(physics&&g.simulation&&i.motionOK&&i.forward>.35f&&i.speed>2.f&&!parkOnly)
                drift091=udi091::driftGuard(i.physical,forceModel.oversteer,forceModel.beta,val(DriftGuardGain)*.01f,p.sat,p.counter,p.counterRelief,p.fxGain);
            if(!g.simulation){p.road=ffb::clamp(p.road*mul);p.damp=ffb::u(p.damp*mul);p.park=ffb::u(p.park*mul);p.slip=ffb::u(p.slip*mul);p.brake=ffb::u(p.brake*mul);}
            if(parkOnly){p.sat=p.road=p.slip=p.impact=p.brake=p.counter=p.counterRelief=p.curbs=p.absVib=0;}
        }
    }
    if(requested&&!road){
        ffb::Gains g=ffbGains();
        float dt=ffbPrevious&&now>ffbPrevious?float(now-ffbPrevious)/1000.f:.016f;
        if(dt>.2f||dt<=0){motoModel30.reset();surface30.reset();dt=.016f;}
        if(motionApi){
            const Vector3 vel=vh::invoke<Vector3>(0x95BE623A0D24F67Eull,car,FALSE),fwd=ENTITY::GET_ENTITY_FORWARD_VECTOR(car);
            roadVerticalOK19=std::isfinite(vel.z)&&std::abs(vel.z)<35.f;roadVertical19=roadVerticalOK19?vel.z:0.f;
            const float norm=fwd.x*fwd.x+fwd.y*fwd.y,ground=vel.x*vel.x+vel.y*vel.y,bound=i.speed+1.5f;
            if(std::isfinite(norm)&&std::isfinite(ground)&&norm>.05f&&norm<1.1f&&ground<=bound*bound&&(i.speed<2.f||ground>.1f*i.speed*i.speed)){
                float inv=1.f/std::sqrt(norm);i.forward=(vel.x*fwd.x+vel.y*fwd.y)*inv;i.side=(vel.x*fwd.y-vel.y*fwd.x)*inv;
                i.heading=std::atan2(fwd.x,fwd.y);i.motionOK=i.headingOK=true;
            }
        }
        if(impactApi)i.contact=ENTITY::HAS_ENTITY_COLLIDED_WITH_ANYTHING(car)!=0;
        if(moto()){
            VhWheel wheels[8]{};count=vehicleWheels(car,wheels,8);
            float mass=0,grip=1;
            massOK=vehicleHandlingGet(car,VH_HANDLING_MASS,&mass)&&std::isfinite(mass)&&mass>=80.f&&mass<=1500.f;
            vehicleHandlingGet(car,VH_HANDLING_GRIP,&grip);
            // Stock motorcycles are single-track. Only identify front from a corroborated
            // non-driven / driven pair; do not assume front/rear layout from car arrays.
            if(count==2&&massOK&&wheels[0].driven!=wheels[1].driven){
                int front=wheels[0].driven?1:0;
                const auto& w=wheels[front];rawRadiusL=w.radius;rawRadiusR=wheels[1-front].radius;
                radiusOK=std::isfinite(w.radius)&&w.radius>.1f&&w.radius<1.5f&&std::isfinite(w.rotationSpeed)&&std::abs(w.rotationSpeed*w.radius)<250.f;
                if(radiusOK&&std::isfinite(w.load)&&w.load>=0&&w.load<20000.f){
                    i.mass=mass;i.grip=grip;i.loadL=i.loadR=w.load*.5f;i.rollingL=i.rollingR=w.rotationSpeed*w.radius;
                    g.wheelbase=std::clamp(g.wheelbase*.55f,1.0f,2.4f);
                    if(forceSource30!=2)motoModel30.reset();
                    physics=motoModel30.update(i,g,dt,p,true);
                    if(physics){source=2;p.counter*=.55f;p.sat*=.8f;p.road=std::clamp(p.road,-.21f,.21f);}
                }
            }
        }
        if(!physics){
            source=boat()?4:3;
            if(forceSource30!=source)surface30.reset();
            physics=surface30.update(boat(),i,g,roadVertical19,roadVerticalOK19,dt,p);
            if(!physics)source=0;
        }
        if(physics){
            float mul=val(FfbMultiplier)/100.f;
            p.sat=ffb::clamp(p.sat*mul);p.counter=std::clamp(p.counter*mul,-.85f,.85f);
            if(!g.simulation){p.road=ffb::clamp(p.road*mul);p.damp=ffb::u(p.damp*mul);p.park=ffb::u(p.park*mul);p.slip=ffb::u(p.slip*mul);p.brake=ffb::u(p.brake*mul);}
            p.master*=val(boat()?BoatFfb:MotoFfb)/100.f;
        }
        ffbPrevious=now;
    }
    forceSource30=source;
    if(!physics){forceModel.reset();motoModel30.reset();surface30.reset();roadDetail19.reset();ffbPrevious=0;}
    p.active=physics?1:0;
    if(!p.active&&!ffbLastActive&&now-ffbLast<100)return;
    p.seq=++ffbSeq;p.tick=GetTickCount64();ffbLast=now;ffbLastActive=p.active!=0;
    bool sent=ffb::write(ffbFile,p);if(!sent){CloseHandle(ffbFile);ffbFile=INVALID_HANDLE_VALUE;}
    if(roadLog&&p.active){
        fprintf(roadLog,"%llu,0x%016llX,%d,%d,%.4f,%.2f,%.2f,%.4f,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f\n",
            (unsigned long long)now,(unsigned long long)vehicleModel,val(RoadEnhanced),p.simulation,i.speed,i.loadL,i.loadR,roadVertical19,roadVerticalOK19,
            roadResult19.commonRate,roadResult19.diffRate,roadResult19.verticalAccel,roadResult19.rough,roadResult19.kick,roadResult19.texture,roadLegacy19,p.road,p.fxGain,p.master,p.motorLimit);
        if(now-roadLogFlush>=250){fflush(roadLog);roadLogFlush=now;}
    }
    if(ffbLog){
        const auto& fm=source==2?motoModel30:forceModel;
        fprintf(ffbLog,"%llu,%u,%d,%d,%d,%u,%d,%d,%d,%d,%d,%.4f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f,%d,%.3f,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%u,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%.5f,%d,%.5f,%.5f,%.5f,%.5f,%d,%d,%.4f,%d,%.5f,%.5f,%.5f,%.5f,%.5f\n",
            (unsigned long long)now,writer,requested,physics,sent,p.active,count,massOK,radiusOK,massCache,radiusCache,
            i.speed,i.loadL,i.loadR,i.rollingL,i.rollingR,rawRadiusL,rawRadiusR,i.mass,i.grip,fm.slip,p.sat,p.damp,p.road,p.slip,p.impact,p.engine,p.brake,p.master,p.minForce,p.park,p.reserved,p.motorLimit,parkOnly,i.motionOK,i.forward,i.side,fm.yaw,fm.frontSlip,fm.rearSlip,fm.understeer,fm.oversteer,fm.response,p.counter,p.counterRelief,fm.counterTarget,fm.counterWeight,fm.beta,i.steer*i.lock,p.simulation,fm.lateralAccel,fm.axleDemand,fm.projectedSlip,fm.brakingSlip,fm.trail,fm.tyreMoment,fm.casterMoment,p.curbs,p.absVib,p.softStop,p.friction,p.inertia,p.smoothingMs,p.responseGamma,p.fxGain,p.slewRate,requested?(geometrySource091?geometrySource091:(steerLockOK?1:2)):0,i.lock,steerLockReadOK,steerLockRaw,fm.centerGuard,fm.preGuardSat,fm.centerSpring,int(vehicleKind),source,roadVertical19,roadVerticalOK19,road?geometry091.estimatedDrift:0.f,drift091.weight,drift091.before,drift091.after,i.physical);
        if(!p.active||now-ffbFlush>=250){fflush(ffbLog);ffbFlush=now;}
    }
}
// Independent handling telemetry and reversible per-vehicle runtime profile.
FILE* handlingLog=nullptr;
udihandling::Session handlingSession;
Entity handlingCar{}; uint64_t handlingModel=0,handlingApplyAt=0,handlingSampleAt=0,handlingFlush=0;
float handlingExtra=0;
bool handlingExistApi=false;
const uint32_t handlingFields[udihandling::Fields]={
    VH_HANDLING_BRAKE_FORCE,VH_HANDLING_BRAKE_BIAS,VH_HANDLING_STEERING_LOCK,
    VH_HANDLING_GRIP,VH_HANDLING_TRACTION_BIAS,VH_HANDLING_LOW_SPEED_TRACTION_LOSS};
struct HandlingTelemetry {
    Entity entity{};uint64_t at=0;
    float forward=0,side=0,heading=0,yaw=0,beta=0,frontLoad=0,rearLoad=0,frontRoll=0,rearRoll=0,frontSlip=0,rearSlip=0;
    int count=0;bool motion=false,yawOK=false,loads=false,rolling=false;
} handlingMotion;
void handlingTelemetryStep(uint64_t now){
    if(!driver||!road||!car.valid()){handlingMotion={};return;}
    if(handlingMotion.entity==car&&handlingMotion.at&&now-handlingMotion.at<35)return;
    const auto old=handlingMotion;handlingMotion={};
    auto& h=handlingMotion;h.entity=car;h.at=now;
    if(motionApi){
        const Vector3 vel=vh::invoke<Vector3>(0x95BE623A0D24F67Eull,car,FALSE);
        const Vector3 fwd=ENTITY::GET_ENTITY_FORWARD_VECTOR(car);
        const float norm=fwd.x*fwd.x+fwd.y*fwd.y,ground=vel.x*vel.x+vel.y*vel.y;
        if(std::isfinite(norm)&&std::isfinite(ground)&&norm>.05f&&norm<1.1f&&ground<=(speed+1.5f)*(speed+1.5f)&&
           (speed<2.f||ground>.1f*speed*speed)){
            const float inv=1.f/std::sqrt(norm);
            h.forward=(vel.x*fwd.x+vel.y*fwd.y)*inv;h.side=(vel.x*fwd.y-vel.y*fwd.x)*inv;
            h.heading=std::atan2(fwd.x,fwd.y);h.motion=true;
            h.beta=std::atan2(h.side,std::max(std::abs(h.forward),.5f));
            if(old.motion&&old.entity==car&&now>old.at&&now-old.at<=250){
                h.yaw=std::remainder(h.heading-old.heading,6.28318530718f)/(float(now-old.at)*.001f);
                h.yawOK=std::isfinite(h.yaw)&&std::abs(h.yaw)<15.f;
            }
        }
    }
    VhWheel wh[8]{};h.count=vehicleWheels(car,wh,8);
    if(h.count>=4&&h.count<=8){
        bool loadOK=true,rollOK=true;int nr=h.count-2;
        for(int j=0;j<h.count;++j){
            const auto& w=wh[j];const bool front=j<2;
            if(!std::isfinite(w.load)||w.load<0||w.load>150000.f)loadOK=false;
            else if(front)h.frontLoad+=w.load;else h.rearLoad+=w.load;
            if(!std::isfinite(w.radius)||!std::isfinite(w.rotationSpeed)||w.radius<.1f||w.radius>1.5f)rollOK=false;
            else if(front)h.frontRoll+=std::abs(w.rotationSpeed*w.radius)*.5f;
            else h.rearRoll+=std::abs(w.rotationSpeed*w.radius)/float(nr);
        }
        h.loads=loadOK&&h.frontLoad>100&&h.rearLoad>100&&h.frontLoad+h.rearLoad>1000.f;
        h.rolling=rollOK&&h.motion&&std::abs(h.forward)>2.f;
        if(h.rolling){
            const float v=std::max(std::abs(h.forward),2.f);
            h.frontSlip=std::clamp((h.frontRoll-v)/v,-2.f,2.f);
            h.rearSlip=std::clamp((h.rearRoll-v)/v,-2.f,2.f);
        }
    }
}
// Alpha18: native straight-line stabilizing contribution, independent of FFB.
FILE* straightLog=nullptr;
uint64_t straightAt=0,straightFlush=0,straightRecordAt=0;
Entity straightCar{};
udistraight::Filter straightFilter;
udistraight::Result straightResult;
udistraight::Input straightInput;
void resetStraightLine(){
    straightFilter.reset();straightResult={};straightInput={};straightAt=0;straightCar={};
}
float straightLineCorrection(uint64_t now){
    const auto& h=handlingMotion;
    if(straightCar!=car){resetStraightLine();straightCar=car;}
    const float dt=straightAt&&now>straightAt?float(now-straightAt)*.001f:.016f;
    straightAt=now;
    const bool fresh=h.at&&now>=h.at&&now-h.at<=85&&h.entity==car;
    // The existing verified native getter probes the game's original value;
    // never use our overridden engine-after value as feedback.
    straightInput={armed&&exclusiveMode()&&steerProbeOK&&steerLockOK&&rawOK&&driver&&road&&
        fresh&&h.motion&&h.yawOK&&h.loads&&h.forward>2.f,
        speed,steering,steerLock,h.yaw,h.beta,steerProbe,brake};
    const udistraight::Config c{val(StraightEnable)!=0,val(StraightStrength)*.01f,val(StraightCap)*.01f};
    straightResult=straightFilter.step(straightInput,c,dt);
    return straightResult.applied;
}
void straightLineUi(float x,float y){
    char b[140];snprintf(b,sizeof b,"Native: %+.3f | retained: %+.3f",straightInput.native,straightResult.applied);
    label(b,x+.012f,y+.365f,.015f,straightResult.reason==5?accent:muted);
    snprintf(b,sizeof b,"Yaw %.1f deg/s | intended %.1f deg/s",straightInput.yaw*57.29578f,straightResult.intentYaw*57.29578f);
    label(b,x+.012f,y+.395f,.014f,muted);
    label("Only exclusive Direct Wheel, 35-65+ km/h.",x+.012f,y+.435f,.013f,muted);
    label("Preserves a verified native counter-yaw signal.",x+.012f,y+.465f,.013f,muted);
    label("Fades out in turns, strong braking and slides.",x+.012f,y+.495f,.013f,muted);
    label("OFF restores exact Alpha17 steering commands.",x+.012f,y+.525f,.013f,muted);
}
void straightRecord(uint64_t now){
    if(!straightLog||!armed||!road||now-straightRecordAt<30)return;
    straightRecordAt=now;
    const auto& h=handlingMotion;const auto& r=straightResult;
    const long long age=h.at&&now>=h.at?(long long)(now-h.at):-1;
    fprintf(straightLog,"%llu,0x%016llX,%d,%d,%d,%d,%d,%d,%lld,%.4f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%d\n",
        (unsigned long long)now,(unsigned long long)vehicleModel,val(DirectMode),exclusiveMode(),val(StraightEnable),val(StraightStrength),val(StraightCap),straightInput.valid,age,
        speed,steeringInput,steering,gas,brake,h.yaw,h.beta,steerProbe,r.intentYaw,r.residual,r.speedWeight,r.centreWeight,r.slipWeight,r.brakeWeight,r.yawWeight,r.intentWeight,r.target,r.applied,directsteer::bias(steering),biasSent,exclusive::fromBits(exclusive::lastBeforeBits.load()),exclusive::fromBits(exclusive::lastAfterBits.load()),r.reason);
    if(now-straightFlush>=250){fflush(straightLog);straightFlush=now;}
}

void handlingEvent(const char* event){
    char b[220];snprintf(b,sizeof b,"UDI handling: %s model=0x%016llX supported=0x%02X owned=0x%02X writes=%d failures=%d conflicts=%d",
        event,(unsigned long long)handlingModel,handlingSession.mask(),handlingSession.ownedMask(),handlingSession.writes,handlingSession.failures,handlingSession.conflicts);
    modLog(b);
}
bool restoreHandling(){
    if(!handlingSession.captured)return true;
    if(!handlingCar.valid()||!ENTITY::DOES_ENTITY_EXIST(handlingCar)){
        // During loading or focus loss, retry before assuming the entity is gone.
        if(!fg||(state&~VH_STATE_MENU))return false;
        handlingEvent("entity no longer exists");
    }else if(vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull,handlingCar)!=handlingModel){
        handlingEvent("entity identity changed - no writes");
    }else{
        auto get=[](int f,float& x){return vehicleHandlingGet(handlingCar,handlingFields[f],&x)!=0;};
        auto set=[](int f,float x){return vehicleHandlingSet(handlingCar,handlingFields[f],x)!=0;};
        if(!handlingSession.restore(get,set))return false;
        handlingEvent("restored original values");
    }
    handlingSession={};handlingCar={};handlingModel=0;handlingApplyAt=0;handlingExtra=0;return true;
}
void handlingStep(uint64_t now){
    const bool wanted=handlingExistApi&&armed&&driver&&road&&val(HandlingEnable)&&car.valid();
    if(handlingSession.captured&&(!wanted||handlingCar!=car||handlingModel!=vehicleModel)){
        if(!restoreHandling())return;
    }
    if(!wanted)return;
    auto get=[](int f,float& x){return vehicleHandlingGet(handlingCar,handlingFields[f],&x)!=0;};
    auto set=[](int f,float x){return vehicleHandlingSet(handlingCar,handlingFields[f],x)!=0;};
    if(!handlingSession.captured){
        handlingCar=car;handlingModel=vehicleModel;handlingSession.capture(get);handlingApplyAt=0;handlingExtra=0;
        handlingEvent("captured stock settings");
    }
    if(handlingApplyAt&&now-handlingApplyAt<100)return;
    const float dt=handlingApplyAt?float(now-handlingApplyAt)*.001f:.1f;handlingApplyAt=now;
    udihandling::Config cfg{val(HandlingBrake),val(HandlingBias),val(HandlingLock),val(HandlingGrip),val(HandlingTraction),val(HandlingLowSpeed),val(HandlingEbd)};
    const auto& stockLock091=handlingSession.slots[udihandling::SteeringLock];
    // Preserve a verified high-angle setup rather than shrinking it with the
    // standard road-car handling percentage. No changes to unreported fields.
    if(udi091::preserveWideLock(val(DriftAdaptive)!=0,stockLock091.supported,stockLock091.stock))cfg.lock=100;
    const auto& h=handlingMotion;const auto& bias=handlingSession.slots[udihandling::BrakeBias];
    const bool loadOK=h.loads&&h.count==4&&h.entity==car&&now-h.at<=150&&bias.supported;
    const float front=loadOK?h.frontLoad/(h.frontLoad+h.rearLoad):0.f;
    float goal=udihandling::extraBias(udihandling::target(udihandling::BrakeBias,bias.stock,cfg),front,brake,speed,cfg.ebd,loadOK);
    handlingExtra=cfg.ebd?udihandling::smoothExtra(handlingExtra,goal,dt):0.f;
    const int writes=handlingSession.writes,fail=handlingSession.failures,conflicts=handlingSession.conflicts;
    handlingSession.apply(cfg,handlingExtra,get,set);
    if(handlingSession.writes!=writes&&writes==0)handlingEvent("initial profile applied");
    if(handlingSession.failures!=fail||handlingSession.conflicts!=conflicts){
        static uint64_t warned=0;if(!warned||now-warned>2000){handlingEvent("read/write refused or external change");warned=now;}
    }
    // Read the native lock again so the existing FFB model uses the applied geometry.
    float lock=0;if(vehicleHandlingGet(car,VH_HANDLING_STEERING_LOCK,&lock)&&udihandling::valid(udihandling::SteeringLock,lock)){
        steerLock=steerLockRaw=lock;steerLockReadOK=steerLockOK=true;
    }
}
void handlingRecord(uint64_t now){
    if(!handlingLog||!driver||!road||!handlingMotion.at||now-handlingSampleAt<40)return;
    handlingSampleAt=now;const auto& h=handlingMotion;const bool owned=handlingSession.captured&&handlingCar==car;
    fprintf(handlingLog,"%llu,0x%016llX,%d,%d,%d,%d,%d,%u,%u,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%d,%d,%.4f,%.4f,%.4f,%.4f,%d,%d,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.4f",
        (unsigned long long)now,(unsigned long long)vehicleModel,armed,val(DirectMode),val(FfbEnable),val(HandlingEnable),owned,
        owned?handlingSession.mask():0,owned?handlingSession.ownedMask():0,owned?handlingSession.writes:0,owned?handlingSession.failures:0,owned?handlingSession.conflicts:0,
        speed,steering,gas,brake,h.motion,h.yawOK,h.forward,h.side,h.yaw,h.beta,h.count,h.loads,h.frontLoad,h.rearLoad,h.frontRoll,h.rearRoll,h.frontSlip,h.rearSlip,owned?handlingExtra:0.f);
    for(int f=0;f<udihandling::Fields;++f){
        float actual=0;const bool read=vehicleHandlingGet(car,handlingFields[f],&actual)&&udihandling::valid(f,actual);
        const auto& slot=handlingSession.slots[f];const bool stock=owned&&slot.supported;
        fprintf(handlingLog,",%d,%.5f,%.5f",read,stock?slot.stock:read?actual:0.f,read?actual:0.f);
    }
    fprintf(handlingLog,",%d\n",h.rolling);
    if(now-handlingFlush>=250){fflush(handlingLog);handlingFlush=now;}
}

void handlingUi(float x,float y){
    char b[128];snprintf(b,sizeof b,"Profile: %s | fields: 0x%02X / owned: 0x%02X",
        !handlingExistApi?"unavailable":!val(HandlingEnable)?"OFF":handlingSession.captured?"LIVE":"waiting for wheel ON",
        handlingSession.mask(),handlingSession.ownedMask());
    label(b,x+.012f,y+.435f,.013f,handlingSession.ownedMask()?accent:muted);
    label("Stock-relative values; pp = percentage points.",x+.012f,y+.465f,.013f,muted);
    label("Load-aware bias is optional; 0 = fixed bias.",x+.012f,y+.495f,.013f,muted);
    label("OFF restores saved values; FFB tuning unchanged.",x+.012f,y+.525f,.013f,muted);
}
int lookDirection=0;bool lookSent=false,lookProbeApi=false,lookBehind=false;float lookHeading=0;
void lookStep(){
    lookDirection=0;lookSent=lookBehind=false;lookHeading=0;
    if(!armed||!drivingUiOK()||!fg||!driver||!road)return;
    const bool left=mappedHeld(udimap::LookLeft),right=mappedHeld(udimap::LookRight),back=mappedHeld(udimap::LookBack);
    // Verified action hashes in this build's input action table: INPUT_LOOK_LR
    // and INPUT_LOOK_BEHIND. No virtual pad, key injection or camera override.
    if(back){lookDirection=2;if(!cockpit.owns(car,GetTickCount64()))lookSent=PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,joaat("INPUT_LOOK_BEHIND"),1.f)!=0;}
    else if(left!=right){lookDirection=left?-1:1;if(!cockpit.owns(car,GetTickCount64()))lookSent=PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,joaat("INPUT_LOOK_LR"),float(lookDirection))!=0;}
    if(lookDirection&&lookProbeApi){
        float heading=CAM::GET_GAMEPLAY_CAM_RELATIVE_HEADING();
        if(std::isfinite(heading))lookHeading=heading;
        lookBehind=CAM::IS_GAMEPLAY_CAM_LOOKING_BEHIND()!=0;
    }
}
void record(ULONGLONG now){
    if(!logFile||(!armed&&now-lastLog<100))return;
    lastLog=now;
    fprintf(logFile,"%llu,%u,%llu,%d,%d,%d,%d,%u,%d,%d,%d,%d,%.5f,%.5f,%.5f,%.5f,%d,%u,%d,%d,%d,%.5f,%.5f,%.5f,%.4f,%.0f,%.0f,%.0f,%d,%u,%d,%d,%.5f,%.5f,%.5f,%.5f,%d,%d,%d,%d,0x%016llX,%.5f,%d,%d,%d,%d,%d,%.5f,%.5f,%d,%d,%d,%d,%d,%llu,%llu,%d,%llu,%llu,%llu,%d,%d,%d,%d,%llu,%llu,%llu,%llu,%.5f,%.5f,%u,0x%08X,%d,%.5f,%d,%.5f,%d,%d,%d,%.5f,%d,%d,%d,%d,%llu,%u,%u\n",
      (unsigned long long)now,writer,(unsigned long long)packet.sample,rawOK,fg,driver,road,state,menu,pending,armed,calibValid(),steering,gas,brake,clutch,physicalGear,packet.gearMask,steerOK,gasOK,brakeOK,observedS,observedG,observedB,speed,rpm,gear,firstGear,
      pedalApi,pedalFaults,steerProbeOK,steerLockOK,steerProbe,steerLock,steering*steerLock,previousSteer,
      packet.wheel,packet.gas,packet.brake,packet.clutch,(unsigned long long)vehicleModel,
      armed?requestedGas:0.f,lastGasOK,lastBrakeOK,val(DirectMode),directSteerApi,steerSent,biasSent,previousBias,
      val(Continuity),fallbackSent,frameCountApi,gameFrame,frameDelta,
      (unsigned long long)scriptTicks,(unsigned long long)frameGaps,watchRegistered,
      (unsigned long long)watchTotal.load(std::memory_order_relaxed),
      (unsigned long long)watchOwn.load(std::memory_order_relaxed),
      (unsigned long long)watchZero.load(std::memory_order_relaxed),
      exclusiveMode(),exclusiveApi,controlCandidate!=0,exclusiveSent,
      (unsigned long long)exclusive::reads.load(),(unsigned long long)exclusive::overrides.load(),
      (unsigned long long)exclusive::candidateReads.load(),(unsigned long long)exclusive::candidateOverrides.load(),
      exclusive::fromBits(exclusive::lastBeforeBits.load()),exclusive::fromBits(exclusive::lastAfterBits.load()),
      exclusive::lastTag.load(),exclusive::lastCallerRva.load(),enabled,steeringInput,steerLockReadOK,steerLockRaw,val(SpeedCenterGain),lookDirection,lookSent,lookHeading,lookBehind,int(vehicleKind),activeDegrees(),rawSource,(unsigned long long)(packet.tickMs&&GetTickCount64()>=packet.tickMs?GetTickCount64()-packet.tickMs:0),boat()?boatGasAction:0u,boat()?boatBrakeAction:0u);
    if(!armed||now-lastFlush>=250){fflush(logFile);lastFlush=now;} // avoid disk flush every script tick
}
void cleanup(){stopSetup32();udiClutch091::stop();udiAudio27::stop();exclusive::clear();watchActive.store(false,std::memory_order_release);if(owner)inputOwnerPop(owner);owner=0;closeBridge();if(rawShared)UnmapViewOfFile(rawShared);if(rawMapping)CloseHandle(rawMapping);rawShared=nullptr;rawMapping=nullptr;if(logFile){fclose(logFile);logFile=nullptr;}if(claimMenu)inputRelease(claimMenu);if(claimOff)inputRelease(claimOff);if(claimHead)inputRelease(claimHead);if(claimRecovery)inputRelease(claimRecovery);}
void ensureReader(uint64_t now){
    if(setup32.active||!hardwareConfigured32||!supported||rawOK||now<readerRetry32)return;readerRetry32=now+5000;
    HANDLE existing=OpenMutexW(SYNCHRONIZE,FALSE,udiraw::mutexName);
    if(existing){CloseHandle(existing);return;}
    constexpr const wchar_t* exe=udipath31::reader;
    constexpr const wchar_t* work=udipath31::root;
    // Escape backslashes for C++ source.
    wchar_t cmd[1300]{};swprintf_s(cmd,L"\"%ls\" --game-pid %lu",exe,GetCurrentProcessId());
    STARTUPINFOW si{};si.cb=sizeof si;PROCESS_INFORMATION pi{};
    if(CreateProcessW(exe,cmd,nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,work,&si,&pi)){CloseHandle(pi.hThread);CloseHandle(pi.hProcess);modLog("UDI reader launched with game lifetime");}
    else modLog("UDI reader launch failed; will retry");
}
// Named light API candidate: exact descriptor hashes used by SET_VEHICLE_INDICATOR_LIGHTS
// in supported build 1.0.2.1 (left 0xE91D4563, right 0xF9C8D7FC).
// Use named native setter/getter only, never raw offsets. Modes 0,0 match ordinary indicator call.
namespace hazard22 {
constexpr uint64_t setHash=0x322DBCF7D628E999ull,getHash=0x67AB7A0838693A63ull,flagHash=0x4D649D5A69C1BD17ull;
constexpr uint32_t left=0xE91D4563u,right=0xF9C8D7FCu;
bool available(){return nativeExists(setHash)&&nativeExists(getHash)&&nativeExists(0xD1F0E9882BD42914ull);}
bool get(Entity v,uint32_t h){return vh::invoke<BOOL>(getHash,v,h)!=0;}
bool flag(Entity v,uint32_t h){return nativeExists(flagHash)&&vh::invoke<BOOL>(flagHash,v,h)!=0;}
void set(Entity v,uint32_t h,bool on){vh::invoke<void>(setHash,v,h,on?TRUE:FALSE,0,0);}
struct State {
    Entity owner{};bool pending=false,active=false,priorL=false,priorR=false;
    uint64_t started=0,lastCheck=0,asymSince=0;
    bool owns()const{return pending||active;}
    void log(Entity v,const char* result,bool l,bool r){
        char b[160];snprintf(b,sizeof b,"UDI hazards22: %s readback L=%d R=%d flags %d %d",result,l,r,owner.valid()&&flag(v,left),owner.valid()&&flag(v,right));modLog(b);
        if(indicatorLog){fprintf(indicatorLog,"%llu,0x%016llX,%d,3,-1,%d,%s,%d,%d\n",(unsigned long long)GetTickCount64(),(unsigned long long)vehicleModel,gameFrame,active||pending,result,l,r);fflush(indicatorLog);}
    }
    void stop(bool restorePrior,const char* reason){
        if(owns()&&owner.valid()&&available()&&ENTITY::DOES_ENTITY_EXIST(owner)){
            set(owner,left,false);set(owner,right,false);
            if(restorePrior){
                if(priorL)set(owner,left,true);
                if(priorR)set(owner,right,true);
            }
            log(owner,reason,get(owner,left),get(owner,right));
        }
        owner={};pending=active=false;started=lastCheck=asymSince=0;
    }
    bool start(Entity v,uint64_t now){
        if(!available())return false;
        owner=v;priorL=get(v,left);priorR=get(v,right);started=now;lastCheck=asymSince=0;pending=true;
        // An existing synchronous logical pair is left intact until user toggles off.
        set(v,left,true);set(v,right,true);
        const bool l=get(v,left),r=get(v,right);
        log(v,"named_pair_requested",l,r);return true;
    }
    int check(uint64_t now){
        if(!owns()||!owner.valid())return 0;
        if(!available()||!ENTITY::DOES_ENTITY_EXIST(owner)){owner={};pending=active=false;return -1;}
        if(pending&&now-started<75)return 0;
        if(now-lastCheck<75)return 0;
        lastCheck=now;const bool l=get(owner,left),r=get(owner,right);
        if(l&&r){asymSince=0;if(pending){pending=false;active=true;log(owner,"both_logical_on",l,r);return 1;}return 0;}
        // A synchronized OFF phase is valid after seeing both ON. When awaiting first ON,
        // allow a normal blink cycle, but reject persistent asymmetric output promptly.
        if(!l&&!r){asymSince=0;if(active||now-started<1100)return 0;}
        else{if(!asymSince)asymSince=now;if(now-asymSince<125)return 0;}
        // No repeated rewriting and no fake one-side hazard: restore previous state.
        log(owner,"pair_rejected",l,r);stop(true,"restored_previous");return -1;
    }
};
}
void vehicleExtras(){
    static Entity last{};static bool high=false,interior=false;static int lights=0;
    static udiindicator::State indicators;static hazard22::State hazards;static int indicatorFrame=-1;
    if(!driver||!road||!fg||!drivingUiOK()||!rawOK){
        if(fg&&drivingUiOK()&&hazards.owns()&&(!driver||!road))hazards.stop(true,"context_left");
        return;
    }
    if(last!=car){if(hazards.owns())hazards.stop(true,"vehicle_changed");last=car;high=interior=false;lights=0;indicators.reset();indicatorFrame=-1;}
    bool L=mappedPressed(udimap::SignalLeft),R=mappedPressed(udimap::SignalRight),H=mappedPressed(udimap::Hazards);
    const auto now=GetTickCount64();
    const int hazardResult=hazards.check(now);
    if(hazardResult==1)say("Hazard logical pair active - verify lamps");
    if(hazardResult<0)say("Hazard pair rejected - previous lights restored");
    if(H){
        if(hazards.owns()){hazards.stop(false,"off");indicators.reset();say("Hazards OFF");}
        else if(hazards.start(car,now)){say("Hazards: checking both logical lights");}
        else{say("Hazards unavailable: named-light API missing");modLog("UDI hazards22: named light API unavailable");}
    }else if(L||R){
        if(hazards.owns()){hazards.stop(false,"individual_signal");indicators.reset();}
        indicators.select(L,R,false);
    }
    if(!hazards.owns()&&(!frameCountApi||gameFrame<0||gameFrame!=indicatorFrame)&&nativeExists(0x1561A233A564614Aull)){
        const auto cmd=indicators.next();
        if(cmd.valid){
            indicatorFrame=gameFrame;
            // The installed native accepts two independent bool parameters.
            // Serialize the left/right writes across actual frames instead of
            // assuming simultaneous writes are retained by the lighting system.
            VEHICLE::SET_VEHICLE_INDICATOR_LIGHTS(car,cmd.left?TRUE:FALSE,cmd.on?TRUE:FALSE);
            char b[160];snprintf(b,sizeof b,"UDI indicator: mode=%d side=%s requested=%d frame=%d",int(indicators.mode),cmd.left?"left":"right",cmd.on,gameFrame);modLog(b);
            if(indicatorLog){fprintf(indicatorLog,"%llu,0x%016llX,%d,%d,%d,%d,sent,-1,-1\n",(unsigned long long)GetTickCount64(),(unsigned long long)vehicleModel,gameFrame,int(indicators.mode),cmd.left,cmd.on);fflush(indicatorLog);}
        }
    }
    if(mappedPressed(udimap::Headlights)&&nativeExists(0x6AD351829D60F5F1ull)){lights=(lights+1)%3;VEHICLE::SET_VEHICLE_LIGHTS(car,lights==1?2:lights==2?1:0);}
    if(mappedPressed(udimap::HighBeam)&&nativeExists(0x9408EC238C9C66B2ull)){high=!high;VEHICLE::SET_VEHICLE_FULLBEAM(car,high);}
    if(mappedPressed(udimap::InteriorLight)&&nativeExists(0x0A0EB658A09199B2ull)){interior=!interior;VEHICLE::SET_VEHICLE_INTERIORLIGHT(car,interior);}
    
}
void script(){
    if(!udipath31::init(self,true)){modLog("UDI: cannot initialize portable data directory");return;}
    hardwareConfigured32=udisetup32::configured();selectedWheel34=udiname34::configured(udipath31::hardware);supported=getGameVersion()==build;controlsAvailable=supported&&checkNatives();
    pedalApi=supported&&getHookFeature("vehiclePedal")==1;
    steerProbeApi=supported&&nativeExists(0x44C7D18B3358FD04ull);
    directSteerApi=supported&&nativeExists(0x1611B03C7B2551EEull);
    frameCountApi=supported&&nativeExists(0x030EFF3E882056A7ull);
    if(directSteerApi)watchRegistered=nativeWatch(0x1611B03C7B2551EEull,steerWatch)!=0;
    engineApi=supported&&nativeExists(0x3465D18749B305EBull);
    loadSettings();mapper.load();loadShortcuts();modLog(val(HeadEnable)?"UDI settings loaded: Head Tracking ON":"UDI settings loaded: Head Tracking OFF");if(!udiBox::init())s[TransWrites].value=0; // persisted settings, build verified
    handlingExistApi=supported&&nativeExists(0xD1F0E9882BD42914ull);
    motionApi=supported&&nativeExists(0x95BE623A0D24F67Eull)&&nativeExists(0xA44F6468DBED263Full);
    lookProbeApi=supported&&nativeExists(0xFB7667553B540AC9ull)&&nativeExists(0x02FB2A5D701F2DB0ull);
    if(supported){cockpit.init();stockHead.init();}
    boneApi=supported&&nativeExists(0x3893EDB145357016ull)&&nativeExists(0x8D09B8C0C54C5889ull);
    impactApi=supported&&nativeExists(0x38B06F0020E78AE1ull);
    if(supported&&steerProbeApi)exclusiveApi=exclusive::install(self);
    modLog(exclusiveApi?"UDI Wheel: exclusive steering reader hook installed (build and bytes verified)":"UDI Wheel: exclusive steering reader unavailable");
    wchar_t file[1200];swprintf_s(file,L"%lswheel_v0.9.1_live_%lu_%llu.csv",udipath31::root,GetCurrentProcessId(),(unsigned long long)GetTickCount64());
    logFile=_wfsopen(file,L"w",_SH_DENYNO);
    if(logFile)fputs("tick_ms,pid,sample,raw_ok,foreground,driver,road,state,menu,pending,armed,cal_valid,steer,gas,brake,clutch,h_gear,gear_mask,steer_accept,gas_accept,brake_accept,read_steer,read_gas,read_brake,speed_mps,rpm,raw_gear,first_forward,direct_pedal_api,command_faults,steer_probe_ok,steer_lock_ok,steer_probe_raw,steer_lock_rad,steer_expected_rad,prev_command_steer,raw_wheel,raw_gas,raw_brake,raw_clutch,model_hash,requested_gas_direct,last_gas_accept,last_brake_accept,direct_steer_mode,direct_steer_api,steer_command_sent,steer_bias_sent,prev_steer_bias,continuity_mode,continuity_sent,frame_api,game_frame,frame_delta,script_ticks,armed_missed_frames,watch_registered,game_bias_calls_all,game_bias_calls_car,game_bias_calls_car_zero,exclusive_mode,exclusive_api,control_confirmed,exclusive_publish,engine_reads,engine_overrides,candidate_reads,candidate_overrides,engine_before,engine_after,engine_before_tag,engine_caller_rva,enabled,steering_before_speed,native_lock_read_ok,native_lock_raw,speed_center_gain,look_direction,look_sent,look_relative_heading,look_behind,vehicle_kind,active_effective_degrees,raw_source,input_age_ms,boat_gas_action,boat_brake_action\n",logFile);
    wchar_t ff[1200];swprintf_s(ff,L"%lsffb_v0.9.1_live_%lu_%llu.csv",udipath31::root,GetCurrentProcessId(),(unsigned long long)GetTickCount64());
    ffbLog=_wfsopen(ff,L"w",_SH_DENYNO);
    if(ffbLog)fputs("tick_ms,reader_pid,requested,physics_valid,sent,mode,wheel_count,mass_ok,radius_ok,mass_cached,radius_cached,speed_mps,load_left_N,load_right_N,tread_left_mps,tread_right_mps,raw_radius_left_m,raw_radius_right_m,mass_kg,handling_grip,slip_proxy,sat,damping,road,slip_vibration,collision,engine,brake,master,min_force,parking,verified_wheel,motor_limit,park_only,motion_valid,forward_mps,side_mps,yaw_rad_s,front_slip_rad,rear_slip_rad,understeer,oversteer,progressive_response,counter_torque,counter_damping_relief,counter_target_rad,counter_weight,beta_rad,steer_angle_rad,simulation,lateral_accel,axle_demand,projected_slip,braking_slip,pneumatic_trail,tyre_moment,caster_moment,curb_proxy,abs_proxy,soft_stop,friction,inertia,smoothing_ms,response_gamma,fx_intensity,slew_rate,lock_source,lock_used_rad,native_lock_read_ok,native_lock_raw,centre_guard,sat_before_guard,centre_spring,vehicle_kind,force_source,vertical_mps,vertical_valid,drift_geometry_blend,drift_guard_weight,outward_force_before,outward_force_after,physical_steering\n",ffbLog);
    wchar_t tr[1200];swprintf_s(tr,L"%lstrans_v0.9.1_live_%lu_%llu.csv",udipath31::root,GetCurrentProcessId(),(unsigned long long)GetTickCount64());
    transLog=_wfsopen(tr,L"w",_SH_DENYNO);
    if(transLog)fputs("tick_ms,armed,direct,mode,layout_ok,probe_ok,applied,shifter,actual_gear,raw_target,count,first,reverse_slot,selector,requested_gear,speed,physical_gas,physical_brake,physical_clutch,gas_command,brake_command,rejected,devices,clutch_actual_a,clutch_actual_b,clutch_open_flag,actual_low,actual_high,requested_low,requested_high,requested_engagement,coast_assist,rev_audio_enabled,rev_audio_pedal,free_rev_target,native_audio_state,native_audio_requested_load,native_audio_store1_hits,native_audio_store2_hits,native_audio_increases,native_audio_last_before,native_audio_last_after,vehicle_kind,physical_rev_written,physical_rev_allowed,open_verified_ms,clutch_torque_scale,clutch_native_mismatch,clutch_immediate_readback_ok,actual_rpm,clutch_type,native_clutch_state,native_clutch_active,native_clutch_confirmed,native_open_confirmed,native_free_rev,native_post_hits,native_flag_hits,native_solver_hits,native_torque_hits,native_zero_hits,native_reset_hits,native_torque_corrections,native_pre_coupling,native_applied_coupling,native_torque_before,native_open_age_ms,revision\n",transLog);
    wchar_t cb[1200];swprintf_s(cb,L"%lscockpit_v0.9.1_live_%lu_%llu.csv",udipath31::root,GetCurrentProcessId(),(unsigned long long)GetTickCount64());
    cabLog=_wfsopen(cb,L"w",_SH_DENYNO);
    if(cabLog)fputs("tick_ms,model_hash,physical_degrees,target_wheel_degrees,steering,visual_bone,bone_rot_x,bone_rot_y,bone_rot_z,camera_active,camera_failed,camera_state,bone_name,pose_valid,stationary,center_reference_valid,stock_wheel_y_deg,target_minus_stock_deg\n",cabLog);
    wchar_t ca[1200];swprintf_s(ca,L"%lscamera_v0.9.1_live_%lu_%llu.csv",udipath31::root,GetCurrentProcessId(),(unsigned long long)GetTickCount64());
    cameraLog=_wfsopen(ca,L"w",_SH_DENYNO);
    if(cameraLog)fputs("tick_ms,model_hash,state,udi_menu,armed,height_cm,forward_cm,custom_fov,horizontal_fov_deg,pitch_deg,stock_native_fov,requested_native_fov,rendered_native_fov,pose_error_m,look_yaw_deg,hide_requested,hide_api,character_hidden,visibility_owned,tracking_enabled,tracking_state,tracking_frames,tracking_yaw,tracking_pitch,tracking_roll,tracking_x_m,tracking_y_m,tracking_z_m,foot,auto_cockpit,position_mode,tracking_scope,attachment,attachment_error,attachment_switches,render_losses,attachment_fallbacks,anchor_cached,anchor_x,anchor_y,anchor_z,mouse_source,mouse_dx,mouse_dy,mouse_yaw,mouse_pitch,mouse_idle_ms,mouse_returning,mouse_events,attach_writes,coord_writes,rot_writes,fov_writes,transform_frame,actual_foot,foot_allowed,cab_adjust_enabled,native_head_state,native_head_target_yaw,native_head_target_pitch,native_head_yaw,native_head_pitch,native_head_raw_yaw,native_head_raw_pitch,native_head_input_lr,native_head_input_ud,native_head_sent_lr,native_head_sent_ud,native_head_writes,native_head_yaw_unit,native_head_pitch_unit,native_head_yaw_polarity,native_head_pitch_polarity,native_head_raw_target_yaw,native_head_raw_target_pitch,native_head_filtered_yaw,native_head_filtered_pitch,native_head_predicted_yaw,native_head_predicted_pitch,native_head_yaw_rate,native_head_pitch_rate,native_head_target_yaw_rate,native_head_target_pitch_rate,native_head_error_yaw,native_head_error_pitch,native_head_integral_yaw,native_head_integral_pitch,native_head_mouse_yaw,native_head_mouse_pitch,native_head_mouse_idle_ms,native_head_mouse_returning,native_head_guard_reason,native_head_guard_count,native_head_packet_age_ms,native_head_step_ms,native_head_smoothing_ms,native_head_response,native_head_prediction_ms,native_head_frame,native_fp_flag,native_fp_seated,native_fp_rendering,native_fp_game_distance,native_fp_final_distance,native_fp_limit,native_fp_reason,native_fp_latched\n",cameraLog);
    wchar_t hh[1200];swprintf_s(hh,L"%lshandling_v0.9.1_live_%lu_%llu.csv",udipath31::root,GetCurrentProcessId(),(unsigned long long)GetTickCount64());
    handlingLog=_wfsopen(hh,L"w",_SH_DENYNO);
    if(handlingLog)fputs("tick_ms,model_hash,armed,direct_wheel,ffb_enabled,handling_enabled,profile_captured,supported_mask,owned_mask,writes,failures,conflicts,speed_mps,steer,gas,brake,motion_valid,yaw_valid,forward_mps,side_mps,yaw_rad_s,beta_rad,wheel_count,loads_valid,front_load_N,rear_load_N,front_roll_mps,rear_roll_mps,front_long_slip,rear_long_slip,ebd_extra,brake_force_ok,brake_force_stock,brake_force_actual,brake_bias_ok,brake_bias_stock,brake_bias_actual,lock_ok,lock_stock,lock_actual,grip_ok,grip_stock,grip_actual,traction_bias_ok,traction_bias_stock,traction_bias_actual,low_speed_loss_ok,low_speed_loss_stock,low_speed_loss_actual,rolling_valid\n",handlingLog);
    wchar_t ss[1200];swprintf_s(ss,L"%lsstraight_v0.9.1_live_%lu_%llu.csv",udipath31::root,GetCurrentProcessId(),(unsigned long long)GetTickCount64());
    straightLog=_wfsopen(ss,L"w",_SH_DENYNO);
    if(straightLog)fputs("tick_ms,model_hash,direct,exclusive,stability_enabled,strength_percent,limit_percent,telemetry_valid,telemetry_age_ms,speed_mps,steering_before_speed,steer,gas,brake,yaw_rad_s,beta_rad,native_probe,intent_yaw_rad_s,residual_yaw_rad_s,speed_weight,centre_weight,slip_weight,brake_weight,yaw_weight,intent_weight,correction_target,correction_applied,driver_bias,final_bias,engine_before,engine_after,reason\n",straightLog);
    wchar_t rl[1200];swprintf_s(rl,L"%lsroad_v0.9.1_live_%lu_%llu.csv",udipath31::root,GetCurrentProcessId(),(unsigned long long)GetTickCount64());
    roadLog=_wfsopen(rl,L"w",_SH_DENYNO);
    if(roadLog)fputs("tick_ms,model_hash,enhanced,simulation,speed_mps,load_left_N,load_right_N,vertical_mps,vertical_valid,common_load_rate,differential_load_rate,vertical_accel_hp,roughness,kick,texture,legacy_road,final_road,fx_intensity,master,motor_limit\n",roadLog);
    wchar_t il[1200];swprintf_s(il,L"%lsindicator_v0.9.1_live_%lu_%llu.csv",udipath31::root,GetCurrentProcessId(),(unsigned long long)GetTickCount64());
    indicatorLog=_wfsopen(il,L"w",_SH_DENYNO);
    if(indicatorLog)fputs("tick_ms,model_hash,game_frame,requested_mode,left_side,requested_on,result,logical_left,logical_right\n",indicatorLog);
    refreshShortcutClaims();claimOff=claimChord({ 'K',udi26::Ctrl|udi26::Alt },"Wheel emergency off");
    claimRecovery=claimChord(udi26::recovery,"Wheel menu recovery");
    keyboardHandlerRegister(onKey);
    char startup[100],keyText[48];udi26::describe(menuShortcut,keyText,sizeof keyText);
    snprintf(startup,sizeof startup,"OFF - v0.9.1 | %s menu",keyText);
    say(supported&&controlsAvailable&&pedalApi?startup:"OFF - unsupported build or missing API");
    bool previousGas=false;uint64_t pedalReadyAt=0;
    for(;;){
      auto now=GetTickCount64();persistenceTick(now);sampleFrame();vehicle();rawOK=!setup32.active&&readBridge(now);ensureReader(now);loadCabProfile();if(setup32.active&&fg&&menu)setup32.tick(now);if(!hardwareConfigured32&&!setup32.active)strcpy_s(bridgeStatus,"Hardware not configured - open Hardware setup");
      const bool cameraF7=cabF7.exchange(false,std::memory_order_acq_rel);
      if(rawOK)steering=road?curves::speedSteer(steeringInput,speed,val(SpeedCenterGain)/100.f,float(val(SpeedStart)),float(val(SpeedFull))):steeringInput;
      if(menu&&(!fg||(state&~VH_STATE_MENU)||!inputOwnerIsTop(owner)))closeMenu();
      transProbe(now);
      if(car!=engineCar&&driver){engineCar=car;engineOff=false;engineStartSuppressUntil=0;}
      mapper.update(now,writer,!setup32.active&&fg&&!(state&~VH_STATE_MENU));
      if(rawOK){char deviceName[48]{};if(mapper.ready&&udiname34::selected(mapper.current,GetTickCount64(),writer,selectedWheel34,deviceName))snprintf(bridgeStatus,sizeof bridgeStatus,"Wheel: %s | connected",deviceName);else strcpy_s(bridgeStatus,"Wheel connected | name unavailable");}
      
      
      
      for(int a=0;a<udimap::Count;a++)if(mapper.pressed[a]){char b[128];snprintf(b,sizeof b,"UDI mapped action: %s",udimap::labels[a]);modLog(b);}
      if(mapper.pressed[udimap::Emergency])off("OFF - mapped emergency stop");
      else if(mapper.pressed[udimap::MenuToggle]){if(menu)closeMenu();else openMenu();}
      else if(mappedPressed(udimap::ToggleControl)){
          if(enabled)off("OFF - stopped by user (mapped toggle)");
          else start();
      }
      else if(mappedPressed(udimap::EngineToggle))engineToggle(now);
      else if(mappedPressed(udimap::ModeNext)&&drivingUiOK()){
          int next=(val(TransMode)+1)%3;
          if(next==uditrans::Real){auto cfg=transConfig();cfg.mode=next;if(!uditrans::slotsOK(cfg))next=uditrans::HPattern;}
          char event[200];snprintf(event,sizeof event,"UDI mode change: %s -> %s | %.1f km/h | gear=%d slot=%d gas=%.2f brake=%.2f clutch=%.2f",uditrans::modeName(val(TransMode)),uditrans::modeName(next),speed*3.6f,transProbeOK?transView.logical(transView.now):99,physicalGear,gas,brake,clutch);
          modLog(event);s[TransMode].value=next;persistRegular(TransMode);say(uditrans::modeName(next));
          // Keep the original stock snapshot. Logic hands off from the actual gear
          // and still protects reverse and unsafe manual downshifts.
      }
      bool keyboardGas=fg&&!menu&&((GetAsyncKeyState('W')&0x8000)||(GetAsyncKeyState(VK_UP)&0x8000));
      bool physicalGas=rawOK&&gas>.08f;
      autoEngineStep(now,physicalGas&&!previousGas,keyboardGas);
      if(!physicalGas&&rawOK&&gas<.025f&&safe()&&!keyboardGas){if(!pedalReadyAt)pedalReadyAt=now;}else if(!physicalGas)pedalReadyAt=0;
      if(val(AutoSwitch)&&(!road||val(TransWrites))&&!menu&&!autoInhibit&&!enabled&&!engineOff&&!keyboardGas&&physicalGas&&!previousGas&&pedalReadyAt&&now-pedalReadyAt>=250&&safe()&&(!road||transProbeOK)&&speed<.35f&&std::abs(steering)<.08f&&brake<.025f&&clutch<.025f&&
         (!road||physicalGear==0||(val(TransMode)==uditrans::Real&&(physicalGear==val(AutoDSlot)||physicalGear==val(AutoSSlot)||physicalGear==val(AutoMSlot))))){
         enabled=true;armed=true;pending=false;armedCar=car;armedControl=controlCandidate;transLogic.reset();watchA.store(car.a);watchB.store(car.b);watchActive.store(true);say("ON - accelerator activated wheel");
      }
      if(physicalGas)pedalReadyAt=0;previousGas=physicalGas;
      handlingTelemetryStep(now); // read-only motion sample before steering publication
      vehicleExtras();drive(now);revAudioStep(now);
      handlingStep(now);handlingRecord(now);straightRecord(now);
      if(!armed&&transSession.owned)transRelease();
      if(armed&&drivingUiOK()){
          if(mappedHeld(udimap::Handbrake))PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,joaat("INPUT_VEH_HANDBRAKE"),1.f);
          if(mappedHeld(udimap::Horn))PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,joaat("INPUT_VEH_HORN"),1.f);
      }
      lookStep();
      headTracker.update(val(HeadEnable)!=0,now,headConfig());
      Entity cameraPed{};
      bool actualFoot=false,footAllowed=false;
      const bool cameraUi=supported&&fg&&drivingUiOK();
      if(cameraUi){
          cameraPed=PLAYER::PLAYER_PED_ID();
          if(cameraPed.valid()&&nativeExists(0x4C80A64DFE011982ull)){
              actualFoot=PED::IS_PED_ON_FOOT(cameraPed)!=0;
              if(actualFoot&&val(HeadEnable)&&val(HeadScope)){
                  footAllowed=true;
                  if(nativeExists(0x7736AFC7CCE82124ull)&&PED::IS_PED_DEAD_OR_DYING(cameraPed,TRUE))footAllowed=false;
                  if(nativeExists(0xA7E3A4AAB81B1688ull)&&PED::IS_PED_RAGDOLL(cameraPed))footAllowed=false;
                  if(nativeExists(0xED6A4B3D621CD89Cull)&&PED::IS_PED_SWIMMING(cameraPed))footAllowed=false;
                  // Preserve normal weapon aiming/shooting and special gameplay camera contexts.
                  if((GetAsyncKeyState(VK_RBUTTON)&0x8000)||(nativeExists(0x32F80E5ECB9E97D7ull)&&PED::IS_PED_SHOOTING(cameraPed)))footAllowed=false;
                  if(nativeExists(0x26A8372BB81C7A4Full)&&nativeExists(0xB41E31626C906982ull)&&PLAYER::IS_PLAYER_FREE_AIMING(PLAYER::GET_PLAYER_INDEX()))footAllowed=false;
              }
          }
      }
      const bool stockWanted=cameraUi&&driver&&supportedVehicle()&&val(HeadEnable)&&!cameraF7;
      if(!stockWanted||cockpit.handle)stockHead.clearView();
      const bool stockFirstBefore=stockWanted&&!cockpit.handle&&stockHead.eligible(cockpit,cameraPed,car,speed);
      const bool mousePrepare=val(MouseEnable)&&cameraUi&&(val(CabEnable)||val(HeadEnable));
      const bool mouseCapture=mousePrepare&&!menu&&!cameraF7&&((cockpit.handle>0&&((driver&&road)||footAllowed))||stockFirstBefore);
      mouseStep(mousePrepare,mouseCapture,now);
      cockpit.step(val(CabEnable)!=0,val(CabAuto)!=0,val(CabPositionMode)!=0,cameraUi&&driver&&road,actualFoot,footAllowed,cameraF7,car,cameraPed,vehicleModel,now,val(CabHeight)*.01f,val(CabDistance)*.01f,val(CabFovEnable)!=0,val(CabFov),val(CabTilt),lookDirection,val(CabHide)!=0,headTracker.pose,speed,frameCountApi?gameFrame:-1,val(MouseEnable)!=0,val(HeadEnable)!=0,mouseDX,mouseDY,val(MouseGain)*.01f,val(MouseReturnDelay),val(MouseInvertY)!=0,joaat("DEFAULT_SCRIPTED_CAMERA"));
      const bool stockWantedNow=stockWanted&&!cockpit.handle;
      const bool stockFirstNow=stockWantedNow&&(stockFirstBefore||stockHead.eligible(cockpit,cameraPed,car,speed));
      const auto stockPose=headTracker.state==2?udihead::decode(headTracker.packet,headConfig()):udihead::Pose{};
      const uint64_t poseAge=headTracker.fresh.seen&&now>=headTracker.fresh.last?now-headTracker.fresh.last:0;
      stockHead.step(stockWantedNow,stockFirstNow,car,now,frameCountApi?gameFrame:-1,headTracker.state,stockPose,poseAge,lookDirection,val(MouseEnable)!=0,mouseSource==2,mouseDX,mouseDY,val(MouseGain)*.01f,val(MouseReturnDelay),val(MouseInvertY)!=0,float(val(NativeHeadSmooth)),val(NativeHeadResponse)*.01f,float(val(NativeHeadPrediction)),joaat("INPUT_LOOK_LR"),joaat("INPUT_LOOK_UD"));
      static uint64_t cameraLast=0;
      if(cameraLog&&(val(CabEnable)||val(HeadEnable))&&now-cameraLast>=(stockHead.state==2||stockHead.state==5?50ull:250ull)){
          cameraLast=now;
          fprintf(cameraLog,"%llu,%llu,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.3f,%.2f,%d,%d,%d,%d,%d,%d,%llu,%.3f,%.3f,%.3f,%.4f,%.4f,%.4f,%d,%d,%d,%d,%d,%.4f,%llu,%llu,%llu,%d,%.4f,%.4f,%.4f,%d,%.2f,%.2f,%.3f,%.3f,%llu,%d,%llu,%llu,%llu,%llu,%llu,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.5f,%.5f,%.4f,%.4f,%d,%d,%llu,%.4f,%.4f,%.1f,%.1f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f,%.4f,%.3f,%.3f,%llu,%d,%d,%llu,%llu,%.1f,%d,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%d,%d\n",(unsigned long long)now,(unsigned long long)vehicleModel,cockpit.status,menu,armed,val(CabHeight),val(CabDistance),val(CabFovEnable),val(CabFov),val(CabTilt),cockpit.fov,cockpit.requestedFov,cockpit.renderedFov,cockpit.poseError,cockpit.lookYaw,val(CabHide),cockpit.visibility.api,cockpit.visibility.hidden,cockpit.visibility.changed,val(HeadEnable),headTracker.state,(unsigned long long)headTracker.frames,headTracker.pose.yaw,headTracker.pose.pitch,headTracker.pose.roll,headTracker.pose.x,headTracker.pose.y,headTracker.pose.z,cockpit.foot,val(CabAuto),val(CabPositionMode),val(HeadScope),cockpit.attachment,cockpit.attachmentError,(unsigned long long)cockpit.switches,(unsigned long long)cockpit.renderLosses,(unsigned long long)cockpit.fallbacks,cockpit.anchorFromFile,cockpit.anchor.x,cockpit.anchor.y,cockpit.anchor.z,mouseSource,mouseDX,mouseDY,cockpit.mouse.yaw,cockpit.mouse.pitch,(unsigned long long)cockpit.mouse.idle(now),cockpit.mouse.returning,(unsigned long long)cameraMouse.events,(unsigned long long)cockpit.attachWrites,(unsigned long long)cockpit.coordWrites,(unsigned long long)cockpit.rotWrites,(unsigned long long)cockpit.fovWrites,cockpit.transformFrame,actualFoot,footAllowed,val(CabEnable),stockHead.state,stockHead.targetYaw,stockHead.targetPitch,stockHead.actualYaw,stockHead.actualPitch,stockHead.rawYaw,stockHead.rawPitch,stockHead.commandYaw,stockHead.commandPitch,stockHead.sentYaw,stockHead.sentPitch,(unsigned long long)stockHead.writes,stockhead25::deg,stockhead25::deg,stockhead25::polarity,stockhead25::polarity,stockHead.requestedYaw,stockHead.requestedPitch,stockHead.filtered.yaw,stockHead.filtered.pitch,stockHead.yaw.predicted,stockHead.pitch.predicted,stockHead.yaw.actualRate,stockHead.pitch.actualRate,stockHead.yaw.targetRate,stockHead.pitch.targetRate,stockHead.yaw.error,stockHead.pitch.error,stockHead.yaw.integral,stockHead.pitch.integral,stockHead.mouse.yaw,stockHead.mouse.pitch,(unsigned long long)stockHead.mouse.idle(now),stockHead.mouse.returning,stockHead.guardReason,(unsigned long long)stockHead.guardCount,(unsigned long long)stockHead.packetAge,stockHead.stepMs,val(NativeHeadSmooth),val(NativeHeadResponse),val(NativeHeadPrediction),stockHead.lastFrame,stockHead.fpFlag,stockHead.fpSeated,stockHead.fpRendering,stockHead.fpGameDistance,stockHead.fpFinalDistance,stockHead.view.limit,stockHead.view.reason,stockHead.view.latched);
          static uint64_t cameraFlush=0;if(now-cameraFlush>=1000){cameraFlush=now;fflush(cameraLog);}
      }
      static uint64_t cabLast=0;static Entity boneCar{};static int bone=-1;static const char* boneName="none";static bool centerRef=false;static float baseY=0;static uint64_t centerSince=0;
      if(cabLog&&val(VisualDiag)&&armed&&driver&&road&&rawOK&&now-cabLast>=80){
          cabLast=now;
          if(boneApi&&car!=boneCar){
              boneCar=car;bone=-1;boneName="none";centerRef=false;baseY=0;centerSince=0;
              for(const char* name:{"steering","steering_wheel","steeringwheel","steeringwheel_dummy","wheel_steering"}){
                  int b=ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME(car,int(joaat(name)));
                  if(b>=0&&b<2048){bone=b;boneName=name;break;}
              }
          }
          Vector3 r{};
          bool poseOK=false;
          if(bone>=0){r=ENTITY::_GET_HEADING_OF_ENTITY_BONE(car,bone,TRUE,2);poseOK=cabcam::Camera::finite(r);if(!poseOK)r={};}
          float physical=calibValid()?curves::steer(packet.wheel,val(Left),val(Center),val(Right),0,0,1,1,false):0;
          float target=physical*val(PhysicalDegrees)*.5f;
          bool stationary=speed<.20f;
          // Capture a stable stationary center. The Y component is the one shown
          // to vary with steering in the Alpha14 stationary sweep; not a setter.
          if(poseOK&&stationary&&std::abs(target)<4.f){
              if(!centerSince)centerSince=now;
              if(now-centerSince>=320){baseY=r.y;centerRef=true;}
          }else centerSince=0;
          float stockY=(poseOK&&centerRef)?std::remainder(r.y-baseY,6.28318530718f)*57.295779513f:0;
          fprintf(cabLog,"%llu,%llu,%d,%.3f,%.4f,%d,%.4f,%.4f,%.4f,%d,%d,%d,%s,%d,%d,%d,%.3f,%.3f\n",(unsigned long long)now,(unsigned long long)vehicleModel,val(PhysicalDegrees),target,steering,bone,r.x,r.y,r.z,cockpit.handle>0,cockpit.failed,cockpit.status,boneName,poseOK,stationary,centerRef,stockY,(poseOK&&centerRef)?target-stockY:0);
          fflush(cabLog);
      }
      ffbStep(now);pollFfbStatus(now);ui();record(now);transRecord(now);previousSteer=armed?steering:0;previousBias=armed?biasSent:0;lastFrame=now;scriptWait(0);
    }
}
}
BOOL APIENTRY DllMain(HMODULE m,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_ATTACH){self=m;DisableThreadLibraryCalls(m);scriptRegister(m,script);}
    else if(reason==DLL_PROCESS_DETACH){udiClutch091::stop();udiAudio27::stop();exclusive::clear();keyboardHandlerUnregister(onKey);scriptUnregister(m);closeBridge();if(logFile)fclose(logFile);if(ffbLog)fclose(ffbLog);if(transLog)fclose(transLog);if(cabLog)fclose(cabLog);if(cameraLog)fclose(cameraLog);headTracker.close();cameraMouse.close();if(handlingLog)fclose(handlingLog);if(straightLog)fclose(straightLog);if(roadLog)fclose(roadLog);if(indicatorLog)fclose(indicatorLog);mapper.close();if(ffbFile!=INVALID_HANDLE_VALUE)CloseHandle(ffbFile);if(ffbStatusFile!=INVALID_HANDLE_VALUE)CloseHandle(ffbStatusFile);}
    return TRUE;
}

