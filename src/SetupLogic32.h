#pragma once
#include <vector>
#include <algorithm>
#include <cstdlib>
namespace udisetup32 {
struct Axis {int device=-1,id=-1,value=0;};
struct Button {int device=-1,id=-1;};
inline bool same(const Axis& a,const Axis& b){return a.device==b.device&&a.id==b.id;}
inline bool same(const Button& a,const Button& b){return a.device==b.device&&a.id==b.id;}
inline const Axis* find(const std::vector<Axis>& v,const Axis& a){for(const auto& x:v)if(same(x,a))return &x;return nullptr;}
inline bool held(const std::vector<Button>& v,const Button& b){for(const auto& x:v)if(same(x,b))return true;return false;}
inline bool pickAxis(const std::vector<Axis>& baseline,const std::vector<Axis>& now,const std::vector<Axis>& excluded,int device,Axis& out,int& rest){
 int best=0,second=0;Axis pick;int r=0;
 for(const auto& x:now){if(device>=0&&x.device!=device)continue;bool skip=false;for(const auto& a:excluded)if(same(a,x))skip=true;if(skip)continue;
 const auto* old=find(baseline,x);if(!old)continue;int delta=std::abs(x.value-old->value);
 if(delta>best){second=best;best=delta;pick=x;r=old->value;}else second=std::max(second,delta);}
 if(best<2000||second>best*7/10)return false;out=pick;rest=r;return true;
}
inline bool steeringOK(int left,int center,int right){return std::min(left,right)+1000<center&&center+1000<std::max(left,right);}
inline bool pedalOK(int rest,int pressed){return std::abs(rest-pressed)>1000;}
inline bool pickButton(const std::vector<Button>& baseline,const std::vector<Button>& now,const std::vector<Button>& used,int device,Button& out){
 int count=0;for(const auto& b:now){if(b.id<0||b.id>127||(device>=0&&b.device!=device)||held(baseline,b)||held(used,b))continue;out=b;++count;}return count==1;
}
}
