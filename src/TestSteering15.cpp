#include "WheelCurves.h"
#include <cassert>
#include <cstdio>
int main(){
 using curves::speedSteer;
 assert(std::abs(speedSteer(.05f,0,.65f,60,140)-.05f)<.00001f);
 assert(std::abs(speedSteer(.05f,140.f/3.6f,.65f,60,140)-.03254375f)<.00001f);
 assert(std::abs(speedSteer(-.05f,140.f/3.6f,.65f,60,140)+.03254375f)<.00001f);
 assert(speedSteer(1.f,200.f/3.6f,.65f,60,140)==1.f);
 assert(speedSteer(-1.f,200.f/3.6f,.65f,60,140)==-1.f);
 assert(std::abs(speedSteer(.123f,200.f/3.6f,1.f,60,140)-.123f)<.00001f);
 assert(speedSteer(.05f,100.f/3.6f,.65f,60,140)>.0325f);
 puts("PASS Alpha15 progressive steering: low speed unchanged, centred gain, full lock, symmetry, disable.");
}
