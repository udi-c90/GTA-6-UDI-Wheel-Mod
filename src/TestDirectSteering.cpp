#include <cstdio>
#include <limits>
#include "DirectSteering.h"
#include "WheelCurves.h"

int main(){
    const auto near=[](float a,float b){return std::abs(a-b)<0.00001f;};
    using directsteer::bias;
    if(!near(bias(-1.f),1.f)||!near(bias(0.f),0.f)||!near(bias(1.f),-1.f))return 1;
    if(!near(bias(-2.f),1.f)||!near(bias(2.f),-1.f))return 2;
    if(!near(bias(std::numeric_limits<float>::quiet_NaN()),0.f)||!near(bias(std::numeric_limits<float>::infinity()),0.f))return 3;
    for(int pct=-100;pct<=100;++pct){
        const float input=pct/100.f;
        if(!near(bias(input),-input))return 4;
        // Alpha3's direct mapper uses only calibrated wheel input, no speed.
        for(float kmh:{0.f,20.f,50.f,100.f,250.f}){
            (void)kmh;
            if(!near(bias(input),-input))return 5;
        }
    }
    const int left=1358,center=32932,right=64253;
    if(!near(bias(curves::steer(left,left,center,right,0,0,1,1,false)),1.f)||
       !near(bias(curves::steer(center,left,center,right,0,0,1,1,false)),0.f)||
       !near(bias(curves::steer(right,left,center,right,0,0,1,1,false)),-1.f))return 6;
    puts("PASS: bias sign, linearity, saturation, invalid values, calibration endpoints and speed-independent mapping.");
    puts("This is an offline math test, not a validation of GTA VI native behavior.");
    return 0;
}
