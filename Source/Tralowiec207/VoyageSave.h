#pragma once
#include "GameSim.h"
#include <cstring>
#include <type_traits>

// Local Win64 profiles, not an interchange format. Bump schema if member layout changes.
// Contain only numeric game state. No UObject, pointer, chart, settings or input buffers.
namespace Harbor
{
struct VoyageSave
{
    State ship;
    World life;
    Play play;
    int campaign=0;
    int classic=0;
    int preset=0;
};
static_assert(std::is_trivially_copyable_v<VoyageSave>);
constexpr std::uint32_t SaveSchema=0x4e470002u;
constexpr int SaveBytes=sizeof(VoyageSave)+8;
inline std::uint32_t saveHash(const std::uint8_t* bytes, int size)
{
    std::uint32_t h=2166136261u;
    for(int i=0;i<size;++i) h=(h^bytes[i])*16777619u;
    return h;
}
inline void encodeVoyage(const VoyageSave& data, std::uint8_t* bytes)
{
    std::memcpy(bytes,&SaveSchema,4);
    std::memcpy(bytes+4,&data,sizeof(data));
    const auto hash=saveHash(bytes,SaveBytes-4);
    std::memcpy(bytes+SaveBytes-4,&hash,4);
}
inline bool validVoyage(const VoyageSave& data)
{
    const State& s=data.ship;
    const Play& p=data.play;
    if(data.preset<0 || data.preset>7 || data.classic<0 || data.classic>6 ||
       data.campaign<0 || data.campaign>NightReturn || data.campaign!=p.campaign ||
       (data.classic && data.campaign) || s.voyage<0 || s.voyage>7 ||
       s.phase<Sailing || s.phase>Securing || (s.voyage && s.phase!=Sailing) ||
       s.mission<0 || s.mission>9 || s.step<0 || s.step>4 ||
       s.coastalMode!=(data.campaign==Postcard?1:data.campaign==NightReturn?2:0) ||
       (s.coastalMode && (!s.voyage || s.step>=HomeGates)) ||
       s.targets<0 || s.targets>MaxTargets || s.gear<0 || s.gear>GearFault ||
       s.gearType<0 || s.gearType>2 || !(s.sea>=0 && s.sea<=10) ||
       !(s.clock>=0 && s.clock<1440) || !(s.time>=0 && s.time<1.e9) ||
       !(std::abs(s.x)<50000 && std::abs(s.y)<50000 && std::abs(s.yaw)<1000) ||
       !(p.placed>=0 && p.placed<=Drops && std::floor(p.placed)==p.placed) ||
       !(p.next>=0 && p.next<Puffs && std::floor(p.next)==p.next)) return false;
    for(int i=0;i<MaxCivil;++i)
    {
        const double leg=data.life.cleg[i], dir=data.life.cdir[i];
        if(!(leg>=0 && leg<RouteCount[i] && std::floor(leg)==leg && (dir==1 || dir==-1))) return false;
    }
    for(double flock:data.life.bflock)
        if(!(flock>=0 && flock<Flocks && std::floor(flock)==flock)) return false;
    return true;
}
inline bool decodeVoyage(VoyageSave& result, const std::uint8_t* bytes, int count)
{
    if(!bytes || count!=SaveBytes) return false;
    std::uint32_t schema=0,hash=0;
    std::memcpy(&schema,bytes,4);
    std::memcpy(&hash,bytes+SaveBytes-4,4);
    if(schema!=SaveSchema || hash!=saveHash(bytes,SaveBytes-4)) return false;
    VoyageSave temp;
    std::memcpy(&temp,bytes+4,sizeof(temp));
    if(!validVoyage(temp)) return false;
    result=temp;
    return true;
}
}
