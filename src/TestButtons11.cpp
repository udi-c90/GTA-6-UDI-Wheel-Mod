#define NOMINMAX
#include "ButtonMapper.h"
#include <cassert>
#include <cstdio>
int main(){
 udibtn::Packet p{};p.pid=12;p.seq=1;p.tick=1000;p.count=1;
 p.dev[0].id={0x12345678,0x1111,0x2222,{1,2,3,4,5,6,7,8}};
 udibtn::set(p.dev[0],13);udibtn::set(p.dev[0],143);
 assert(udibtn::down(p,p.dev[0].id,13)&&udibtn::down(p,p.dev[0].id,143)&&!udibtn::down(p,p.dev[0].id,144));
 assert(udibtn::fresh(p,1200,12)&&!udibtn::fresh(p,1201,12)&&!udibtn::fresh(p,1001,99));
 udimap::Binding b{p.dev[0].id,143},decoded{};wchar_t x[96]{};
 udimap::encode(b,x,_countof(x));assert(udimap::decode(x,decoded)&&decoded.button==143&&udibtn::equal(decoded.id,b.id));
 udimap::Binding keyboard{};keyboard.vk=VK_F8;udimap::encode(keyboard,x,_countof(x));
 assert(udimap::decode(x,decoded)&&decoded.vk==VK_F8&&decoded.button==-1);
 assert(!udimap::decode(L"KEY:13",decoded)&&!udimap::decode(L"KEY:999",decoded));
 assert(udimap::decode(L"KEY:65",decoded)&&decoded.vk=='A');
 assert(udimap::LookLeft+1==udimap::LookRight&&udimap::LookRight+1==udimap::LookBack);
 assert(wcscmp(udimap::keys[udimap::LookBack],L"look_back")==0);

 HANDLE h=CreateFileW(L"build_temp\\button_test.bin",GENERIC_READ|GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 assert(h!=INVALID_HANDLE_VALUE);assert(udibtn::write(h,p));p.seq=2;p.tick=1001;p.dev[0].buttons[0]=0;assert(udibtn::write(h,p));
 udibtn::Packet q{};assert(udibtn::read(h,q)&&q.seq==2&&!udibtn::down(q,q.dev[0].id,13));CloseHandle(h);
 puts("PASS controller GUID/button identification, POV bounds, keyboard and legacy binding roundtrip, fresh packet and release observation (offline).");
}
