#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cwchar>
namespace udipath31 {
inline wchar_t root[1024]{},tuning[1024]{},bindings[1024]{},hardware[1024]{},profiles[1024]{},anchors[1024]{},wheelPacket[1024]{},buttonPacket[1024]{},ffbPacket[1024]{},ffbStatus[1024]{},reader[1024]{},mouse[1024]{};
template<size_t N> bool file(wchar_t (&out)[N],const wchar_t* name){return swprintf_s(out,L"%ls%ls",root,name)>=0;}
inline bool init(HMODULE module,bool plugin){
    wchar_t m[1024]{};DWORD n=GetModuleFileNameW(module,m,_countof(m));if(!n||n>=_countof(m))return false;
    auto* slash=wcsrchr(m,L'\\');if(!slash)return false;slash[1]=0;
    if(swprintf_s(root,L"%ls%ls",m,plugin?L"UDI_WheelMod\\":L"")<0)return false;
    if(plugin){wchar_t d[1024]{};wcscpy_s(d,root);size_t l=wcslen(d);if(l)d[l-1]=0;DWORD attr=GetFileAttributesW(d);if(attr==INVALID_FILE_ATTRIBUTES){if(!CreateDirectoryW(d,nullptr))return false;}else if(!(attr&FILE_ATTRIBUTE_DIRECTORY))return false;}
    return file(tuning,L"WheelTuning.ini")&&file(bindings,L"ButtonBindings.ini")&&file(hardware,L"WheelHardware.ini")&&file(profiles,L"CockpitProfiles.ini")&&file(anchors,L"CockpitAnchors.ini")&&file(wheelPacket,L"wheel_packets.bin")&&file(buttonPacket,L"button_packets_alpha14.bin")&&file(ffbPacket,L"ffb_commands_alpha14.bin")&&file(ffbStatus,L"ffb_status_alpha14.bin")&&file(reader,L"UDI_WheelReader.exe")&&file(mouse,L"UDI_CameraMouse23.exe");
}
}
