#pragma once
// Ship adapter of the HAURATRONS SINGULARITY ENGINE (SingularityCore.h) for the fictional
// next-generation ship. Shared by Unreal and the browser (SHIPMIND section).
//
// The core stays generic. This file declares the ship's event catalogue, reports the causes
// (preconditions) and the observations, and turns event severity into symptoms through
// existing, bounded channels: extra engine heat on the bridge gauges, a device that drops out
// and warms up again, radar clutter, a radio hiss, bilge water, a navigation lamp, sea fog.
// Nothing here moves the ship, changes its physics or ends a voyage. Every fault either fades
// by itself or is repaired in the engine room or the technical room.
//
// All faults, rooms and values are fictional game mechanics, not real equipment or procedures.
#include "BridgeSim.h"
#include "SingularityCore.h"

namespace Harbor
{
using namespace Hauratrons;
// BEGIN SHIPMIND
constexpr int FaultFuelFilter = 0;
constexpr int FaultCoolingPump = 1;
constexpr int FaultGnss = 2;
constexpr int FaultClutter = 3;
constexpr int FaultBilge = 4;
constexpr int FaultLamp = 5;
constexpr int FaultHiss = 6;
constexpr int FaultFog = 7;
constexpr int ShipKinds = 8;
// Channels the Resonance layer watches.
constexpr int ChTempPort = 0;
constexpr int ChTempStbd = 1;
constexpr int ChSpeed = 2;
constexpr int ChWind = 3;
constexpr int ChVisibility = 4;
constexpr int ChBilge = 5;
constexpr int ChGnss = 6;
constexpr int ChClutter = 7;
// Where a fault is fixed: 0 nowhere (fades), 1 engine room, 2 technical room.
constexpr int RoomNone = 0;
constexpr int RoomEngine = 1;
constexpr int RoomTech = 2;
constexpr double FaultRoom[] = {1, 1, 2, 2, 1, 2, 2, 0};
constexpr double RepairTime = 6.0;

struct Life
{
    double bilge = 0.05;
    double clutter = 0;
    double hiss = 0;
    double lampOut = 0;
    double fogBase = -1;
    double repairKind = -1;
    double repairLeft = 0;
    double repaired = 0;
};

inline void initMind(Singularity& g, Life& l, double seed)
{
    initCore(g,seed);
    l.bilge = 0.05; l.clutter = 0; l.hiss = 0; l.lampOut = 0; l.fogBase = -1; l.repairKind = -1; l.repairLeft = 0; l.repaired = 0;
    // Kind, cooldown s, duration s (0: stays until repaired), growth of severity per s.
    defineKind(g,FaultFuelFilter,900,0,1.0/500);
    setProfile(g,FaultFuelFilter,Survival,0.6); setProfile(g,FaultFuelFilter,Uncertainty,0.5); setProfile(g,FaultFuelFilter,Order,0.3); setProfile(g,FaultFuelFilter,Chaos,0.2);
    setSignature(g,FaultFuelFilter,ChTempPort,1);
    defineKind(g,FaultCoolingPump,900,0,1.0/400);
    setProfile(g,FaultCoolingPump,Survival,0.7); setProfile(g,FaultCoolingPump,Chaos,0.4); setProfile(g,FaultCoolingPump,Stabilisation,0.1);
    setSignature(g,FaultCoolingPump,ChTempStbd,1);
    defineKind(g,FaultGnss,1200,300,1.0/60);
    setProfile(g,FaultGnss,Uncertainty,1); setProfile(g,FaultGnss,Isolation,0.6); setProfile(g,FaultGnss,Discovery,0.3);
    setSignature(g,FaultGnss,ChGnss,-1);
    defineKind(g,FaultClutter,900,240,1.0/30);
    setProfile(g,FaultClutter,Uncertainty,0.7); setProfile(g,FaultClutter,Discovery,0.6); setProfile(g,FaultClutter,Chaos,0.3);
    setSignature(g,FaultClutter,ChClutter,1);
    defineKind(g,FaultBilge,1500,0,1.0/900);
    setProfile(g,FaultBilge,Survival,0.8); setProfile(g,FaultBilge,Order,0.4);
    setSignature(g,FaultBilge,ChBilge,1);
    defineKind(g,FaultLamp,1800,0,1.0/10);
    setProfile(g,FaultLamp,Order,0.7); setProfile(g,FaultLamp,Isolation,0.5);
    defineKind(g,FaultHiss,1500,360,1.0/40);
    setProfile(g,FaultHiss,Discovery,1); setProfile(g,FaultHiss,Isolation,0.7); setProfile(g,FaultHiss,Uncertainty,0.5);
    defineKind(g,FaultFog,2400,600,1.0/120);
    setProfile(g,FaultFog,Isolation,0.9); setProfile(g,FaultFog,Uncertainty,0.6); setProfile(g,FaultFog,Chaos,0.3);
    setSignature(g,FaultFog,ChVisibility,-1);
    g.limitHigh[ChTempPort] = 96; g.limitHigh[ChTempStbd] = 96; g.limitHigh[ChBilge] = 0.5;
}

// Causes: a fault can only start when its precondition holds (value > 0 is also its weight).
inline void causes(Singularity& g, const State& s)
{
    const double port = std::abs(s.port), stbd = std::abs(s.stbd);
    g.need[FaultFuelFilter] = port>0.2 ? 0.2+port : 0.0;              // long running under load
    g.need[FaultCoolingPump] = stbd>0.2 ? 0.2+stbd : 0.0;
    g.need[FaultGnss] = 0.6;                                           // receiver glitch, any time
    g.need[FaultClutter] = 0.3+0.1*s.sea;                              // worse in a rough sea
    g.need[FaultBilge] = s.sea>=3 ? 0.5+0.1*s.sea : 0.0;               // pounding in waves
    g.need[FaultLamp] = isNight(s) ? 0.6 : 0.0;                        // noticed only in the dark
    g.need[FaultHiss] = 0.4;
    g.need[FaultFog] = (s.sea<4 && s.fog<0.3 && !snowing(s)) ? 0.5 : 0.0; // calm, cool air
}

inline void senses(Singularity& g, const Life& l, const State& s, const Bridge& b)
{
    observe(g,ChTempPort,b.tempPort);
    observe(g,ChTempStbd,b.tempStbd);
    observe(g,ChSpeed,sog(s));
    observe(g,ChWind,trueWindSpeed(s));
    observe(g,ChVisibility,visibility(s)/1000.0);
    observe(g,ChBilge,l.bilge);
    observe(g,ChGnss,deviceOn(b,0) ? 1.0 : 0.0);
    observe(g,ChClutter,l.clutter);
}

// Symptoms through bounded channels. Severity is at most 1, so every effect has a ceiling.
inline void symptoms(Singularity& g, Life& l, State& s, Bridge& b, double h)
{
    b.heatPort = 14.0*g.severity[FaultFuelFilter];
    b.heatStbd = 16.0*g.severity[FaultCoolingPump];
    // The receiver drops out now and then and warms up again; the bridge shows dashes meanwhile.
    if (g.severity[FaultGnss]>0.3 && b.power[0]>0 && b.ready[0]<=0 && sgRandom(g)<0.25*h) b.ready[0] = 2.0+3.0*sgRandom(g);
    l.clutter = g.severity[FaultClutter];
    l.hiss = g.severity[FaultHiss];
    l.lampOut = g.severity[FaultLamp]>0.5 ? 1.0 : 0.0;
    if (g.severity[FaultBilge]>0) l.bilge = sgClamp(l.bilge+0.0015*g.severity[FaultBilge]*h,0.0,0.8);
    else l.bilge = sgToward(l.bilge,0.05,0.004*h);
    if (g.severity[FaultFog]>0)
    {
        if (l.fogBase<0) l.fogBase = s.fog;
        setFog(s,l.fogBase+0.7*g.severity[FaultFog]);
    }
    else if (l.fogBase>=0)
    {
        setFog(s,sgToward(s.fog,l.fogBase,h/120.0));
        if (s.fog<=l.fogBase) l.fogBase = -1;
    }
    // Faults that no instrument channel shows are reported by their own monitor.
    if (g.severity[FaultLamp]>0.5 && g.seen[FaultLamp]==0) { g.seen[FaultLamp] = g.time; post(g,BusSymptom,FaultLamp); }
    if (g.severity[FaultHiss]>0.5 && g.seen[FaultHiss]==0) { g.seen[FaultHiss] = g.time; post(g,BusSymptom,FaultHiss); }
}

inline int faultRoom(int k) { return static_cast<int>(FaultRoom[k]); }

// The worst active fault that can be fixed in a room, or -1.
inline int faultIn(const Singularity& g, int room)
{
    int best = -1;
    for (int k=0;k<ShipKinds;++k)
        if (g.severity[k]>0 && faultRoom(k)==room && (best<0 || g.severity[k]>g.severity[best])) best = k;
    return best;
}

// Looking at a room's panel: the player sees Resonance's diagnosis of that room's faults.
inline int inspectRoom(Singularity& g, int room)
{
    const int k = faultIn(g,room);
    if (k>=0) investigate(g,k);
    return k;
}

// Starting a repair takes RepairTime seconds of standing at the panel (lifeTick counts it down).
inline bool startRepair(Singularity& g, Life& l, int room)
{
    const int k = faultIn(g,room);
    if (k<0 || l.repairKind>=0) return false;
    investigate(g,k);
    l.repairKind = k; l.repairLeft = RepairTime;
    return true;
}
inline void cancelRepair(Life& l) { l.repairKind = -1; l.repairLeft = 0; }

inline void lifeTick(Singularity& g, Life& l, State& s, Bridge& b, double h)
{
    causes(g,s);
    senses(g,l,s,b);
    coreTick(g,h);
    if (l.repairKind>=0)
    {
        l.repairLeft -= h;
        const int k = static_cast<int>(l.repairKind);
        if (g.severity[k]<=0) cancelRepair(l);
        else if (l.repairLeft<=0) { resolve(g,k); l.repaired += 1; cancelRepair(l); }
    }
    symptoms(g,l,s,b,h);
}
// END SHIPMIND
}
