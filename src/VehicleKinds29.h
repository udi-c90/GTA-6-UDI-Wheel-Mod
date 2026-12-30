#pragma once
#include <cstdint>
namespace udi29 {
enum class Kind {None,Car,Moto,Boat};
// Local build's model-key catalogue. Standalone, no other mod required.
constexpr uint64_t motoModels[]={
    0x036FE6FD0A3959A0ull, // pulsebike
    0x0664E3ECEF2012C2ull, // cliffhanger
    0x074C429DDE950BC5ull, // sfb1000
    0x10D323D555AC74DBull, // sanchez
    0x303FCE14BF767611ull, // alvinov1
    0x3E6C5CF47EB6609Dull, // lectro
    0x475005FA83394E3Eull, // crusher
    0x502184DCCEADEC47ull, // manchez
    0x51FE21298AB08763ull, // lombike
    0x5CC62112F58B4E42ull, // ragno
    0x64C00B97DCD65192ull, // aphid
    0x736D06980A834213ull, // carbonrs
    0x80E3E11FE143AFD4ull, // erode
    0x87B6C9B709DD0B2Full, // esskey
    0x94A0AD092C470C9Dull, // avarus
    0x9E726DFFC8D22DECull, // sovereign107
    0xA31EFFE428B7274Cull, // nightblade2
    0xA4E829B7E368EF47ull, // nimbe
    0xABC6A0AF403D7B74ull, // zombieb
    0xBBE573F0B7DA49A8ull, // double
    0xC63881012176A9D4ull, // enduro
    0xC7F646CD87F9A2F4ull, // fcr
};
constexpr uint64_t boatModels[]={
    0x00408EADCA42BEF4ull, // seacab
    0x0AF5430C4343839Eull, // blade500
    0x10880FEC5B245C35ull, // airgator
    0x132AA45AE110FEDBull, // torlan
    0x13BE53D008CE965Full, // yakuruna
    0x14B868D41CBF2B96ull, // fortune
    0x1894B0C683E7E218ull, // squalo
    0x1D607A69053F1E1Dull, // seaenchantress
    0x22E9AE3CD4DC5EFFull, // seashark
    0x253F459366E7DC59ull, // dibnah
    0x32C29D59D28ACF7Aull, // nepa
    0x3B2B126772B99471ull, // inflatableflamingo
    0x4788466D317AC90Cull, // lurepredator
    0x56A1339AB42CC155ull, // azure
    0x590417B30B283C70ull, // kayak
    0x59428F74A4FF74E6ull, // shasa
    0x5C11A6E01395A464ull, // sedna
    0x743D62FABE07D567ull, // hemming
    0x786497C08FD081F8ull, // pontoon
    0x7929BE798B1D0469ull, // calder
    0x9B5FFA9D722EF2D7ull, // rhode
    0xAF87F68524660D3Cull, // skivvy
    0xB65A13C589DAA389ull, // inflatabletowring
    0xBACEFD457E065833ull, // marquis
    0xC5BD523449A93C6Full, // flatdeck
    0xC82C4ABAAC7897A2ull, // bombora
    0xCA0D7CD291657C2Aull, // dinghy
    0xE8C66FF6F335D9C2ull, // clarion
    0xEB823EA1DAEE0460ull, // cretacean
    0xEED924E131E0F119ull, // speeder700gt
    0xFA7E8F53297907DCull, // tao
};
template<unsigned N> constexpr bool contains(const uint64_t (&a)[N],uint64_t k){for(auto v:a)if(v==k)return true;return false;}
constexpr Kind classify(bool car,bool boat,uint64_t model){return boat||contains(boatModels,model)?Kind::Boat:contains(motoModels,model)?Kind::Moto:car?Kind::Car:Kind::None;}
constexpr int degrees(Kind k,int car,int moto,int boat){return k==Kind::Moto?moto:k==Kind::Boat?boat:car;}
}
