#include "Paths31.h"
#include <cassert>
#include <cstdio>
int main(){
 assert(udipath31::init(nullptr,false));
 wchar_t exe[1024]{};GetModuleFileNameW(nullptr,exe,_countof(exe));auto* slash=wcsrchr(exe,L'\\');assert(slash);slash[1]=0;
 assert(wcscmp(exe,udipath31::root)==0);
 assert(wcsstr(udipath31::reader,L"UDI_WheelReader.exe")&&wcsstr(udipath31::hardware,L"WheelHardware.ini"));
 assert(udipath31::init(nullptr,true)&&wcsstr(udipath31::root,L"UDI_WheelMod\\"));
 wchar_t folder[1024]{};wcscpy_s(folder,udipath31::root);folder[wcslen(folder)-1]=0;RemoveDirectoryW(folder);
 puts("Alpha31 relocatable plugin/helper directories PASS");
}
