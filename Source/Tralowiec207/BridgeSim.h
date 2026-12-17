#pragma once
// Integrated bridge of the fictional next-generation ship, shared by Unreal and the browser.
// Tools/build_preview.py converts the BRIDGE section to JavaScript with the GAME rules.
//
// Layers: the ship model (HarborSim.h) owns physics and state. This file holds the bridge
// controls (telegraph levers, wheel, autopilot, switches) and the simulated sensors and devices
// (GNSS, gyrocompass, anemometer, sounder, radar list, conning data, alarms). Every reading comes
// from the same State; no screen keeps its own course, speed or position.
//
// All equipment, ranges, warm-up times, fuel and temperatures are fictional game values. The
// electronic chart is a game map and is labelled as not for navigation.
#include "GameSim.h"

namespace Harbor
{
// BEGIN BRIDGE
constexpr int Notches = 11;
constexpr int Devices = 6;
// Device order: 0 GNSS, 1 gyrocompass, 2 radar, 3 chart display, 4 anemometer, 5 sounder.
constexpr double DeviceWarmup[] = {6,4,8,3,1,1};
constexpr double WheelLock = 135;
constexpr double AlarmFuel = 1;
constexpr double AlarmHeat = 2;
constexpr double AlarmShallow = 4;
constexpr double AlarmGnss = 8;
constexpr double AlarmHeel = 16;
constexpr double AlarmGear = 32;
constexpr double AlarmPower = 64;

struct Bridge
{
    double leverPort = 0;
    double leverStbd = 0;
    double wheel = 0;
    double autopilot = 0;
    double setCourse = 0;
    double power[Devices] = {};
    double ready[Devices] = {};
    double night = 0;
    double brightness = 0.8;
    double navLights = 1;
    double searchlight = 0;
    double searchBearing = 0;
    double horn = 0;
    double hornTime = -100;
    double wipers = 0;
    double wiperAngle = 0;
    double wiperDir = 1;
    double fuel = 0.86;
    double tempPort = 62;
    double tempStbd = 62;
    // Extra engine heat from a fault (ShipMind.h); 0 in normal running.
    double heatPort = 0;
    double heatStbd = 0;
    double alarms = 0;
    double acknowledged = 0;
    double range = 1500;
    double chartScale = 2000;
    double depth = 20;
    double scan = 0;
};

inline void initBridge(Bridge& b, const State& s)
{
    b.leverPort = s.portCmd; b.leverStbd = s.stbdCmd;
    b.wheel = clampTo(s.helm,-1.0,1.0)*WheelLock;
    b.setCourse = s.yaw;
    // The ship starts with everything already running; warm-up applies after a power cycle.
    for (int i=0;i<Devices;++i) { b.power[i] = 1; b.ready[i] = 0; }
}

// Telegraph notch -5..5: cmd = notch/5, the same 0.2 steps as the keyboard orders.
inline int notchOf(double cmd) { return static_cast<int>(std::floor(cmd*5.0+0.5)); }
inline void telegraph(State& s, int engine, int notch)
{
    if (s.phase!=Sailing) return;
    const double cmd = clampTo(notch/5.0,-1.0,1.0);
    if (engine==0) s.portCmd = cmd; else s.stbdCmd = cmd;
}

// Compass: 0-360 with correct wrapping, and the signed shortest turn from one heading to another.
inline double headingDeg(double yaw) { const double d = yaw/Rad; return d - 360.0*std::floor(d/360.0); }
inline double turnTo(double fromYaw, double toYaw) { return wrapPi(toYaw-fromYaw); }

// GNSS in the game frame: X north, Y east, from a fixed game origin. Not a real datum.
inline double latitude(const State& s) { return 53.93 + s.x/111300.0; }
inline double longitude(const State& s) { return 14.28 + s.y/65500.0; }
inline double gameX(double lat) { return (lat-53.93)*111300.0; }
inline double gameY(double lon) { return (lon-14.28)*65500.0; }
// Speed over ground is sog() from HarborSim.h.
inline double cog(const State& s) { return std::atan2(speedY(s,0,0),speedX(s,0,0)); }
inline double rateOfTurn(const State& s) { return s.r/Rad*60.0; }
inline double rudderDeg(const State& s) { return s.rudder/Rad; }

// Anemometer. True wind: where it blows from (radians) and its speed. Apparent wind: the wind
// felt on board, true wind minus the ship's own velocity, as an angle off the bow.
inline double trueWindFrom(const State& s) { return std::atan2(-windY(s),-windX(s)); }
inline double trueWindSpeed(const State& s) { return norm2d(windX(s),windY(s)); }
inline double apparentX(const State& s) { return windX(s)-speedX(s,0,0); }
inline double apparentY(const State& s) { return windY(s)-speedY(s,0,0); }
inline double apparentSpeed(const State& s) { return norm2d(apparentX(s),apparentY(s)); }
inline double apparentAngle(const State& s) { return wrapPi(std::atan2(-apparentY(s),-apparentX(s))-s.yaw); }

inline bool deviceOn(const Bridge& b, int i) { return b.power[i]>0 && b.ready[i]<=0; }
inline void switchDevice(Bridge& b, int i, bool on)
{
    if (on && b.power[i]==0) b.ready[i] = DeviceWarmup[i];
    b.power[i] = on ? 1 : 0;
}
inline void setCourseTo(Bridge& b, double yaw) { b.setCourse = wrapPi(yaw); }
inline void stepCourse(Bridge& b, double degrees) { b.setCourse = wrapPi(b.setCourse + degrees*Rad); }

// Autopilot: holds the set course with the rudder, using the gyro. Gives up without the gyro.
inline void autopilotStep(Bridge& b, State& s)
{
    if (b.autopilot==0) return;
    if (b.power[1]==0) { b.autopilot = 0; return; }
    if (!deviceOn(b,1)) return;
    const double err = turnTo(s.yaw,b.setCourse);
    s.helm = clampTo(2.2*err/(10*Rad) - 18.0*s.r,-1.0,1.0);
}

inline double alarmCount(const Bridge& b)
{
    double n = 0;
    for (double bit=1; bit<=64; bit*=2) if (std::floor(b.alarms/bit)-2*std::floor(b.alarms/(2*bit))>0) n += 1;
    return n;
}
inline bool hasAlarm(const Bridge& b, double bit) { return std::floor(b.alarms/bit)-2*std::floor(b.alarms/(2*bit))>0; }

// One step at the model rate, after voyageTick. Animation, devices, consumption and alarms.
inline void bridgeTick(Bridge& b, State& s, const Coast& m)
{
    const double h = Dt;
    autopilotStep(b,s);
    // Levers and wheel follow the commands with a short, visible travel.
    b.leverPort = approach(b.leverPort,s.portCmd,2.5*h);
    b.leverStbd = approach(b.leverStbd,s.stbdCmd,2.5*h);
    b.wheel = approach(b.wheel,clampTo(s.helm,-1.0,1.0)*WheelLock,400.0*h);
    for (int i=0;i<Devices;++i) if (b.power[i]>0 && b.ready[i]>0) b.ready[i] -= h;
    if (b.wipers>0)
    {
        const double rate = b.wipers>1 ? 110.0 : (std::floor(s.time/4.0)-2*std::floor(s.time/8.0)>0 ? 0.0 : 110.0);
        b.wiperAngle += b.wiperDir*rate*h;
        if (b.wiperAngle>80) { b.wiperAngle = 80; b.wiperDir = -1; }
        if (b.wiperAngle<0) { b.wiperAngle = 0; b.wiperDir = 1; }
    }
    else b.wiperAngle = approach(b.wiperAngle,0.0,110.0*h);
    // Fictional fuel use grows with the cube of each shaft; temperatures follow the load.
    b.fuel = bigger(0.0,b.fuel - h*0.0000045*(0.05 + std::pow(std::abs(s.port),3.0) + std::pow(std::abs(s.stbd),3.0)));
    const double load = 0.012*s.sea*shelter(s);
    b.tempPort = approach(b.tempPort,62 + 30*std::abs(s.port) + 25*load*std::abs(s.port) + b.heatPort,0.4*h);
    b.tempStbd = approach(b.tempStbd,62 + 30*std::abs(s.stbd) + 25*load*std::abs(s.stbd) + b.heatStbd,0.4*h);
    b.scan += h;
    if (b.scan>=0.25) { b.scan = 0; b.depth = echo(s,m); }
    if (b.horn>0) b.hornTime = s.time;
    double a = 0;
    if (b.fuel<0.15) a += AlarmFuel;
    if (b.tempPort>96 || b.tempStbd>96) a += AlarmHeat;
    if (deviceOn(b,5) && b.depth<5) a += AlarmShallow;
    if (!deviceOn(b,0)) a += AlarmGnss;
    if (std::abs(s.roll)>15*Rad) a += AlarmHeel;
    if (s.gear==GearFault) a += AlarmGear;
    double off = 0;
    for (int i=0;i<Devices;++i) if (b.power[i]==0) off += 1;
    if (off>0) a += AlarmPower;
    if (a!=b.alarms) b.acknowledged = 0;
    b.alarms = a;
}
// END BRIDGE
}
