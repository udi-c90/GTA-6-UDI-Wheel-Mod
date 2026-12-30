#pragma once
#include <cstdint>
namespace udiui {
inline bool drivingAllowed(uint32_t state,uint32_t modMenuFlag,int top,int owner,bool ownMenu){
    return !(state&~modMenuFlag)&&(top==0||(ownMenu&&owner>0&&top==owner));
}
}
