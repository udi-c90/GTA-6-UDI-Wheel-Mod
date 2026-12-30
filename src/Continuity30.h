#pragma once
#include <cstdint>
#include <algorithm>
namespace udi30 {
// Never extend a command past the original input watchdog.
constexpr uint64_t maxInputAge=200, maxLease=150;
constexpr unsigned lease(uint64_t sample,uint64_t now){
    return sample&&sample<=now&&now-sample<maxInputAge?unsigned(std::min(maxLease,maxInputAge-(now-sample))):0;
}
constexpr bool restartEffect(uint64_t last,uint64_t now,bool paused){return paused||!last||now-last>100;}
}
