#pragma once
#include <cstdint>
namespace udi29 {
struct RecoveryGate {uint64_t retryAt=0;void delay(uint64_t now){retryAt=now+350;}void reset(){retryAt=0;}bool ready(uint64_t now)const{return now>=retryAt;}};
}
