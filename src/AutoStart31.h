#pragma once
namespace udi31 {
struct StartInput{bool setting,context,driver,road,engineAPI,engineOff,rpmValid,acceleratorEdge,neutral,clutch,manual,menu,inhibited;float rpm,speed;bool eligibleControl;unsigned long long sinceEngineAction;};
constexpr bool shouldStart(const StartInput& x){
 return x.setting&&x.context&&x.driver&&x.road&&x.engineAPI&&x.eligibleControl&&!x.menu&&!x.inhibited&&x.acceleratorEdge&&x.speed>=0&&x.speed<.35f&&x.rpmValid&&(x.engineOff||x.rpm<250.f)&&(!x.manual||x.neutral||x.clutch)&&x.sinceEngineAction>=650;
}
}
