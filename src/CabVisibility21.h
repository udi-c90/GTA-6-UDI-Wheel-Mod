#pragma once
namespace cabcam {
struct Visibility {
    bool api=false,changed=false,hidden=false;
    Entity ped{};
    bool init(){
        api=nativeExists(0xD1F0E9882BD42914ull)&&nativeExists(0x805BFB3500369134ull)&&nativeExists(0x37B27ED0E86B4B03ull);
        return api;
    }
    void restore(){
        if(changed&&api&&ped.valid()&&ENTITY::DOES_ENTITY_EXIST(ped)){
            // We only take ownership when the ped was visible before our write.
            ENTITY::SET_ENTITY_VISIBLE(ped,TRUE);
            modLog("UDI cockpit21: player visibility restored");
        }
        changed=false;hidden=false;ped={};
    }
    void step(bool enable,Entity player){
        if(!api||!enable||!player.valid()||!ENTITY::DOES_ENTITY_EXIST(player)){restore();return;}
        if(ped!=player){restore();ped=player;}
        if(ENTITY::IS_ENTITY_VISIBLE(ped)){
            ENTITY::SET_ENTITY_VISIBLE(ped,FALSE);
            if(!changed)modLog("UDI cockpit21: player hidden while adjusted cockpit is active");
            changed=true;
        }
        hidden=ENTITY::IS_ENTITY_VISIBLE(ped)==0;
    }
};
}
