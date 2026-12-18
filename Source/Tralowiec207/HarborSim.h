#pragma once
#include <cmath>
#include "Coast.h"

// Deterministic horizontal dynamics, independent of Unreal. SI units.
// +x along the quay, +y towards it. Body axes forward / starboard, yaw clockwise.
// Parameters are game estimates unless explicitly sourced in Docs/Fizyka.md.
// The delimited subset is also used to build the offline preview.
namespace Harbor
{
// BEGIN MODEL
constexpr double Dt = 1.0 / 120.0;
constexpr double Rad = 0.017453292519943295;
constexpr double Knot = 1852.0 / 3600.0;
constexpr double Length = 38.47;
constexpr double Beam = 7.34;
constexpr double Mass = 199000.0;
constexpr double Rho = 1005.0;
constexpr double BowX = 13.0;
constexpr double SternX = -13.0;
constexpr double BowY = 2.61;
constexpr double SternY = 3.36;
constexpr double Bollard = 15.0;
constexpr double PierY = 0.85;
constexpr double Limit = 180.0;
constexpr double ImpactLimit = 0.38;
constexpr int Sailing = 0;
constexpr int Securing = 1;
constexpr int Berth = 2;
constexpr int Impact = 3;
constexpr int Outside = 4;
constexpr int Timeout = 5;
constexpr int Parted = 6;
constexpr int Aground = 7;
constexpr int Complete = 8;
// Fictional sweep gear states. Game rules only, see Docs/MinesweepingGameplay.md.
constexpr int GearStowed = 0;
constexpr int GearDeploying = 1;
constexpr int GearStreamed = 2;
constexpr int GearRecovering = 3;
constexpr int GearFault = 4;
constexpr int MaxTargets = 8;
constexpr double Gravity = 9.81;
constexpr double Pi = 3.141592653589793;

struct State
{
    double x = -26.0;
    double y = -7.65;
    double yaw = 7.5 * Rad;
    double u = 1.28;
    double v = 0.0;
    double r = 0.0;
    double portCmd = 0.0;
    double stbdCmd = 0.0;
    double helm = 0.0;
    double port = 0.0;
    double stbd = 0.0;
    double rudder = 0.0;
    double time = 0.0;
    double wind = 0.0;
    double currentX = 0.0;
    double currentY = 0.0;
    double worst = 0.0;
    double bowRest = 0.0;
    double sternRest = 0.0;
    double bowForce = 0.0;
    double sternForce = 0.0;
    double hauling = 0.0;
    double held = 0.0;
    double score = 0.0;
    int phase = Sailing;
    int voyage = 0;
    int coastStep = 0;
    double aim = 0;
    double shotTime = -1;
    double flashX = 0;
    double flashY = 0;
    double splashX = 0;
    double splashY = 0;
    int shots = 0;
    int hits = 0;
    int lastHit = 0;
    // Weather 0-10, inspired by the Beaufort scale. Game approximation, see Docs/WeatherSystem.md.
    double sea = 0.0;
    double seaGoal = 0.0;
    double windFrom = -90.0 * Rad;
    double windGoal = -90.0 * Rad;
    int randomWeather = 0;
    double nextWeather = 90.0;
    double seed = 20701.0;
    double heave = 0.0;
    double pitch = 0.0;
    double roll = 0.0;
    double maxSea = 0.0;
    // Sea fog 0-1, independent of the wind. Visual and visibility only, no forces.
    double fog = 0.0;
    // 1.0: fictional sweep types (0 contact, 1 acoustic, 2 electromagnetic) and their game meters,
    // and the gun elevation used by the gun camera. Defaults keep every earlier result identical.
    int gearType = 0;
    double power = 2.0;
    double heat = 0.0;
    double charge = 1.0;
    double pulseTime = -100.0;
    double sweepRange = 0.0;
    double elev = 0.0;
    // Local clock in minutes (0-1439) and day of the year. Presentation only.
    double clock = 930.0;
    double day = 196.0;
    int clockRun = 0;
    // 0 legacy voyage, 1 postcard, 2 return after dark. Keep mission IDs stable.
    int coastalMode = 0;
    double coldSeconds = 0;
    // Fictional contact sweep and training targets.
    int gear = GearStowed;
    double gearOut = 0.0;
    double strain = 0.0;
    double tension = 0.0;
    double maxStrain = 0.0;
    int faults = 0;
    int targets = 0;
    double areaX = 4600.0;
    double areaY = -2700.0;
    double areaHalf = 400.0;
    double areaSeed = 1.0;
    int found = 0;
    int cleared = 0;
    double foundTime = -100.0;
    double clearTime = -100.0;
    int trainingShots = 0;
    // Mission system. 0 keeps the 0.2 free cruise and target range unchanged.
    int mission = 0;
    int step = 0;
    double rampFrom = 0.0;
    double rampTo = 0.0;
    double rampTime = 0.0;
    double dist = 0.0;
};

inline double clampTo(double n, double lo, double hi)
{
    return n < lo ? lo : (n > hi ? hi : n);
}
inline double approach(double n, double to, double by)
{
    return n + clampTo(to - n, -by, by);
}
inline double signedSq(double n) { return n * std::abs(n); }
inline double norm2d(double a, double b) { return std::sqrt(a*a + b*b); }
inline double bigger(double a, double b) { return a > b ? a : b; }

inline double pointX(const State& s, double x, double y)
{
    return s.x + x*std::cos(s.yaw) - y*std::sin(s.yaw);
}
inline double pointY(const State& s, double x, double y)
{
    return s.y + x*std::sin(s.yaw) + y*std::cos(s.yaw);
}
// Velocities s.u, s.v are relative to a uniform current. Contacts use ground speed.
inline double speedX(const State& s, double x, double y)
{
    return (s.u-y*s.r)*std::cos(s.yaw) - (s.v+x*s.r)*std::sin(s.yaw) + s.currentX;
}
inline double speedY(const State& s, double x, double y)
{
    return (s.u-y*s.r)*std::sin(s.yaw) + (s.v+x*s.r)*std::cos(s.yaw) + s.currentY;
}
inline double sog(const State& s)
{
    return norm2d(speedX(s,0,0),speedY(s,0,0));
}
inline double bowGap(const State& s) { return -pointY(s,BowX,BowY); }
inline double sternGap(const State& s) { return -pointY(s,SternX,SternY); }
inline double closing(const State& s)
{
    return bigger(std::abs(speedY(s,BowX,BowY)),std::abs(speedY(s,SternX,SternY)));
}
inline double lineLength(const State& s, bool bow)
{
    const double x = bow ? BowX : SternX;
    const double y = bow ? BowY : SternY;
    return norm2d((bow ? Bollard : -Bollard)-pointX(s,x,y), PierY-pointY(s,x,y));
}
// First outstanding requirement. Both fairleads must be in reach at the same time.
inline int gate(const State& s)
{
    if (std::abs(s.x) > 4.0) return 1;
    if (std::abs(s.yaw) > 6.0*Rad) return 2;
    if (bigger(bowGap(s),sternGap(s)) > 2.65) return 3;
    if (sog(s) > 0.32 || closing(s) > 0.19 || std::abs(s.r) > 0.55*Rad) return 4;
    if (std::abs(s.portCmd)+std::abs(s.stbdCmd) > 0.01) return 5;
    return 0;
}
// The heaving line has to fly over and the eye has to lie on the bollard before a hawser can pull.
constexpr double LinesFast = 4.5;
inline void sendLines(State& s)
{
    if (s.voyage || s.phase != Sailing || gate(s) != 0) return;
    s.phase = Securing;
    s.bowRest = lineLength(s,true);
    s.sternRest = lineLength(s,false);
    s.helm = 0.0;
}
inline void order(State& s, int portStep, int stbdStep)
{
    if (s.phase != Sailing) return;
    s.portCmd = clampTo(s.portCmd + portStep*0.2, -1.0, 1.0);
    s.stbdCmd = clampTo(s.stbdCmd + stbdStep*0.2, -1.0, 1.0);
}
inline void neutral(State& s)
{
    s.portCmd = 0.0;
    s.stbdCmd = 0.0;
}
// Weather 0-10. Approximate, game-oriented relations, never a marine forecast.
// Wind speed follows the empirical Beaufort relation v = 0.836 B^1.5 m/s.
inline double windSpeed(const State& s) { return 0.836*std::pow(s.sea,1.5); }
inline double gustFactor(const State& s)
{
    return 1.0 + 0.14*std::sin(0.31*s.time) + 0.06*std::sin(1.7*s.time+0.4);
}
// Wind blows from windFrom (0 north, 90 deg east). Harbor and voyage share the formula.
inline double windX(const State& s) { return -windSpeed(s)*gustFactor(s)*std::cos(s.windFrom); }
inline double windY(const State& s) { return -windSpeed(s)*gustFactor(s)*std::sin(s.windFrom); }
inline double ramp(double n, double lo, double hi)
{
    const double t = clampTo((n-lo)/(hi-lo),0.0,1.0);
    return t*t*(3.0-2.0*t);
}
// Share of the open-sea wave left at a place: 1 outside, less behind the breakwaters, almost
// nothing in the river, a little more on the lagoon. Smooth, so a wave never changes in one step.
inline double shelterAt(double x, double y)
{
    const double river = 0.09 + 0.13*ramp(x,-2300.0,-1100.0) + 0.30*ramp(x,-1150.0,-250.0) + 0.48*ramp(x,-250.0,700.0);
    const double lagoon = 0.22*(1.0-ramp(x,-13800.0,-13000.0));
    const double beach = ramp(x,-1250.0,-950.0)*(1.0-ramp(y,-760.0,-430.0));
    const double east = ramp(x,-2300.0,-1900.0)*ramp(y,1280.0,1700.0);
    return river + lagoon + (1.0-river)*bigger(beach,east);
}
// The docking basin is always sheltered.
inline double shelter(const State& s) { return s.voyage ? shelterAt(s.x,s.y) : 0.25; }
// Significant wave height of the open bay. It follows the Beaufort table in light winds, then the short
// fetch and the shallow bottom of the southern Baltic hold it back: 2.9 m at 6, 4.7 m at 10.
inline double openWave(const State& s) { return 5.0*std::tanh(0.018*s.sea*s.sea); }
inline double waveHeight(const State& s) { return openWave(s)*shelter(s); }
// Baltic storm waves are short and steep, about 9 s at the strongest.
inline double wavePeriod(const State& s) { return 2.6 + 0.65*s.sea; }
inline double waveOmega(const State& s) { return 2.0*Pi/wavePeriod(s); }
inline double waveNumber(const State& s) { return waveOmega(s)*waveOmega(s)/Gravity; }
// Two deterministic wave trains travel downwind. The renderers use the same surface.
inline double waveAt(const State& s, double x, double y)
{
    const double d = s.windFrom + Pi;
    const double w = waveOmega(s);
    const double k = waveNumber(s);
    const double a = w*s.time - k*(x*std::cos(d) + y*std::sin(d));
    const double b = 1.37*w*s.time - 1.8769*k*(x*std::cos(d+0.35) + y*std::sin(d+0.35)) + 1.3;
    return 0.5*openWave(s)*(s.voyage ? shelterAt(x,y) : 0.25)*(0.69*std::sin(a) + 0.31*std::sin(b));
}
inline double waveBody(const State& s, double a, double b) { return waveAt(s,pointX(s,a,b),pointY(s,a,b)); }
// Representative days are also the save format. Old July/December saves still work.
inline int seasonOf(const State& s)
{
    return s.day<60 || s.day>=335 ? 3 : s.day<152 ? 0 : s.day<244 ? 1 : 2;
}
inline void setSeason(State& s, int index)
{
    const double day = index==0 ? 111 : index==2 ? 288 : index==3 ? 355 : 196;
    if (s.day!=day) s.coldSeconds=0;
    s.day=day;
}
inline double airTemperature(const State& s)
{
    const int k=seasonOf(s);
    return (k==0 ? 10.0 : k==1 ? 21.0 : k==2 ? 8.0 : -2.0)
         + 3.0*std::cos((s.clock-840.0)*Pi/720.0) - 0.45*s.sea - 2.0*s.fog;
}
inline double cloudOf(const State& s)
{
    const int k=seasonOf(s);
    return clampTo(0.15+0.085*s.sea+(k==0 ? 0.08 : k==2 ? 0.24 : k==3 ? 0.18 : 0.0),0.0,1.0);
}
// Smooth deterministic shower fronts. No RNG draws from the ship or flock streams.
inline double rainOf(const State& s)
{
    const int k=seasonOf(s);
    const double front=0.5+0.5*std::sin(s.time/67.0+s.day);
    const double shift=k==0 ? 1.4 : k==2 ? 3.5 : k==3 ? 2.7 : 0.0;
    return clampTo((s.sea-5.5+shift*(0.6+0.8*front))/3.5,0.0,1.0);
}
inline bool snowing(const State& s) { return rainOf(s)>0 && airTemperature(s)<=0; }
inline bool shoreIce(const State& s) { return s.coldSeconds>=90.0 && s.sea<3 && airTemperature(s)<0; }
inline double sprayOf(const State& s) { return clampTo((s.sea-4.0)/5.0,0.0,1.0)*shelter(s); }
// Metres. 24 km in fair weather, about 2 km at level 10 in rain.
inline double visibility(const State& s)
{
    return 24000.0*std::exp(-0.36*bigger(0.0,s.sea-3.0))*(1.0-0.25*rainOf(s))*std::exp(-4.2*s.fog);
}
inline void setFog(State& s, double amount) { s.fog = clampTo(amount,0.0,1.0); }
// Approximate solar position for Swinoujscie (53.92 N, 14.28 E), local civil time
// with summer time between days 87 and 300. Accurate to about a degree for the game.
inline double solarHourAngle(double minutes, double day)
{
    const double b = 2.0*Pi*(day-81.0)/364.0;
    const double eot = 9.87*std::sin(2.0*b) - 7.53*std::cos(b) - 1.5*std::sin(b);
    const double zone = day>=87.0 && day<300.0 ? 2.0 : 1.0;
    const double solar = minutes + 4.0*(14.28-15.0*zone) + eot;
    return (solar/4.0-180.0)*Rad;
}
inline double declination(double day) { return -23.44*Rad*std::cos(2.0*Pi*(day+10.0)/365.0); }
inline double sunElevation(double minutes, double day)
{
    const double lat = 53.92*Rad;
    const double d = declination(day);
    const double h = solarHourAngle(minutes,day);
    return std::asin(std::sin(lat)*std::sin(d) + std::cos(lat)*std::cos(d)*std::cos(h));
}
// Degrees clockwise from north, like a compass bearing, in radians.
inline double sunAzimuth(double minutes, double day)
{
    const double lat = 53.92*Rad;
    const double d = declination(day);
    const double h = solarHourAngle(minutes,day);
    return std::atan2(std::sin(h), std::cos(h)*std::sin(lat) - std::tan(d)*std::cos(lat)) + Pi;
}
inline void setClock(State& s, double minutes)
{
    s.clock = minutes - std::floor(minutes/1440.0)*1440.0;
}
inline void setWeather(State& s, double level)
{
    s.seaGoal = clampTo(std::floor(level+0.5),0.0,10.0);
}
inline void setWind(State& s, double fromRad)
{
    s.windGoal = std::atan2(std::sin(fromRad),std::cos(fromRad));
}
// Deterministic Park-Miller generator stored as an exact double. Same in C++ and JS.
inline double lcg(double n)
{
    const double p = n*16807.0;
    return p - std::floor(p/2147483647.0)*2147483647.0;
}
inline double nextRandom(State& s)
{
    s.seed = lcg(s.seed);
    return s.seed/2147483647.0;
}
inline void weatherStep(State& s)
{
    if (s.clockRun) setClock(s,s.clock+Dt/60.0);
    if (s.voyage && (seasonOf(s)==3 || s.coldSeconds>0))
    {
        const bool freezes=airTemperature(s)<-3 && s.sea<2.5;
        s.coldSeconds=clampTo(s.coldSeconds+(freezes ? Dt : -3.0*Dt),0.0,180.0);
    }
    s.sea = approach(s.sea,s.seaGoal,0.12*Dt);
    const double turn = std::atan2(std::sin(s.windGoal-s.windFrom),std::cos(s.windGoal-s.windFrom));
    s.windFrom += clampTo(turn,-4.0*Rad*Dt,4.0*Rad*Dt);
    s.maxSea = bigger(s.maxSea,s.sea);
}
// Display motion with first-order lags. The horizontal integrator stays the only motion model.
inline void hullMotion(State& s)
{
    const double bow = waveBody(s,13.0,0.0);
    const double aft = waveBody(s,-13.0,0.0);
    const double port = waveBody(s,0.0,-3.0);
    const double stbd = waveBody(s,0.0,3.0);
    // Waves are long compared with the hull, so the ship rides most of the surface.
    const double heaveTo = 0.92*(bow+aft+port+stbd)*0.25;
    const double pitchTo = clampTo(0.8*std::atan((bow-aft)/26.0),-10.0*Rad,10.0*Rad);
    const double rollTo = clampTo(2.4*std::atan((port-stbd)/6.0),-22.0*Rad,22.0*Rad);
    s.heave += (heaveTo-s.heave)*Dt/0.45;
    s.pitch += (pitchTo-s.pitch)*Dt/0.8;
    s.roll += (rollTo-s.roll)*Dt/1.2;
}
inline double shaft(double n, double request)
{
    // Cross neutral before engaging reverse. Exponential spool and rate limit.
    const double target = n*request < -0.001 ? 0.0 : request;
    return approach(n, target, Dt*clampTo(std::abs(target-n)/1.35,0.0,0.38));
}
inline double thrust(double n, double u)
{
    return 76000.0 * signedSq(n) * (n < 0.0 ? 0.66 : 1.0)
         * clampTo(1.0 - 0.041*u*n, 0.45, 1.15);
}
inline double rudderSide(double t, double u, double delta)
{
    // One 1.25 m² rudder behind each duct. Reduced lift in reverse.
    const double q = signedSq(u) + (t > 0.0 ? 0.00049 : 0.00008)*t;
    return -0.5*Rho*1.25*2.8*q*std::sin(delta)*std::cos(delta);
}
inline void tick(State& s)
{
    if (s.phase >= Berth) return;
    s.time += Dt;
    weatherStep(s);
    s.port = shaft(s.port,s.portCmd);
    s.stbd = shaft(s.stbd,s.stbdCmd);
    s.rudder = approach(s.rudder,clampTo(s.helm,-1.0,1.0)*32.0*Rad,6.0*Rad*Dt);
    const double c = std::cos(s.yaw);
    const double sn = std::sin(s.yaw);
    const double tp = thrust(s.port,s.u);
    const double ts = thrust(s.stbd,s.u);
    const double yr = rudderSide(tp,s.u,s.rudder) + rudderSide(ts,s.u,s.rudder);
    double fx = tp + ts - 2150.0*s.u - 1590.0*signedSq(s.u)
              - 0.35*std::abs(yr)*std::sin(std::abs(s.rudder))*(s.u > 0.0 ? 1.0 : -1.0);
    double fy = yr - 11400.0*s.v;
    double mz = (tp-ts)*1.62 - 16.9*yr - 1550000.0*s.r;
    // Forward-flow damping at the aft appendages. A local lateral force and
    // its moment dissipate energy even when the helm is centered.
    const double fin = -10600.0*bigger(0.0,std::abs(s.u)-1.30)*(s.v-15*s.r);
    fy += fin;
    mz -= 15*fin;
    // Cross-flow strips include angular velocity at each station.
    for (int i=0; i<12; ++i)
    {
        const double a = (i-5.5)*3.0;
        const double dy = -0.5*Rho*1.12*1.64*3.0*signedSq(s.v+a*s.r);
        fy += dy;
        mz += dy*a;
    }
    const double wx = windX(s);
    const double wy = windY(s);
    const double air = -sn*(wx-speedX(s,0,0)) + c*(s.wind+wy-speedY(s,0,0));
    const double windLoad = 0.5*1.225*108.0*signedSq(air);
    fy += windLoad;
    mz += 1.8*windLoad;
    // Weather loads are zero at level 0. True wind on the frontal area, wave slopes
    // under the bow and stern, and added resistance. Scaled for play, not certified.
    fx += 0.5*1.225*38.0*signedSq(c*wx+sn*wy);
    const double slopeBow = (waveBody(s,13.0,3.0)-waveBody(s,13.0,-3.0))/6.0;
    const double slopeAft = (waveBody(s,-13.0,3.0)-waveBody(s,-13.0,-3.0))/6.0;
    const double slopeLong = (waveBody(s,13.0,0.0)-waveBody(s,-13.0,0.0))/26.0;
    const double grip = 0.06*Mass*Gravity;
    fx -= 0.5*grip*slopeLong + 30.0*waveHeight(s)*waveHeight(s)*signedSq(s.u);
    fy -= grip*0.5*(slopeBow+slopeAft);
    mz -= grip*0.5*(slopeBow-slopeAft)*9.0;

    // Support points approximate the actual deck outline, not the bounding box.
    for (int i=0; !s.voyage && i<18; ++i)
    {
        const int j = i % 9;
        const double a = j==0 ? -19.235 : j==1 ? -17.0 : j==2 ? SternX : j==3 ? -7.0 :
                         j==4 ? 1.0 : j==5 ? 7.0 : j==6 ? BowX : j==7 ? 17.0 : 19.235;
        const double b = (i<9 ? 1.0 : -1.0)*(j==0 ? 2.65 : j==1 ? 3.02 : j==2 ? SternY :
                          j==3 ? 3.61 : j==4 ? Beam*0.5 : j==5 ? 3.5 : j==6 ? BowY : j==7 ? 1.28 : 0.04);
        const double depth = pointY(s,a,b);
        if (depth <= 0.0) continue;
        const double vn = speedY(s,a,b);
        const double vt = speedX(s,a,b);
        s.worst = bigger(s.worst,vn);
        if (vn > ImpactLimit || std::abs(vt) > 1.15 || depth > 0.42)
        {
            s.phase = Impact;
            return;
        }
        const double normal = bigger(0.0, 400000.0*depth + 235000.0*vn);
        const double tang = -0.24*normal*clampTo(vt/0.08,-1.0,1.0);
        const double dx = c*tang-sn*normal;
        const double dy = -sn*tang-c*normal;
        fx += dx;
        fy += dy;
        mz += a*dy-b*dx;
    }

    if (s.phase == Securing)
    {
        s.hauling += Dt;
        for (int i=0; i<2; ++i)
        {
            const bool bow = i==0;
            const double a = bow ? BowX : SternX;
            const double b = bow ? BowY : SternY;
            const double len = bigger(0.01,lineLength(s,bow));
            const double nx = ((bow ? Bollard : -Bollard)-pointX(s,a,b))/len;
            const double ny = (PierY-pointY(s,a,b))/len;
            const double rate = -nx*speedX(s,a,b) - ny*speedY(s,a,b);
            const double target = norm2d(Bollard-BowX,PierY+Beam*0.5-b)-0.07;
            const double rest = s.hauling<LinesFast ? len : approach(bow ? s.bowRest : s.sternRest,target,0.16*Dt);
            // Slack rope cannot push the hull or exert a damping force.
            const double t = len > rest ? bigger(0.0,44000.0*(len-rest)+41000.0*rate) : 0.0;
            if (bow) { s.bowRest = rest; s.bowForce = t; }
            else { s.sternRest = rest; s.sternForce = t; }
            if (t > 55000.0) { s.phase = Parted; return; }
            const double dx = t*(c*nx+sn*ny);
            const double dy = t*(-sn*nx+c*ny);
            fx += dx;
            fy += dy;
            mz += a*dy-b*dx;
        }
        const bool calm = sog(s)<0.12 && closing(s)<0.10 && std::abs(s.r)<0.3*Rad;
        const bool aligned = std::abs(s.x)<1.2 && std::abs(s.yaw)<3.0*Rad && bigger(bowGap(s),sternGap(s))<1.65;
        s.held = calm && aligned && s.hauling>LinesFast+3.0 ? s.held+Dt : 0.0;
        if (s.held >= 3.0)
        {
            s.phase = Berth;
            s.score = clampTo(100.0 - 90.0*s.worst - 3.0*std::abs(s.x)
                       - std::abs(s.yaw)/Rad - 0.08*s.time,0.0,100.0);
            return;
        }
    }

    // Diagonal effective inertia; skew-symmetric planar Coriolis terms.
    const double mx = Mass*1.06;
    const double my = Mass*1.64;
    const double iz = Mass*9.85*9.85*1.32;
    const double du = (fx + my*s.v*s.r)/mx;
    const double dv = (fy - mx*s.u*s.r)/my;
    const double dr = (mz + (mx-my)*s.u*s.v)/iz;
    s.u += du*Dt;
    s.v += dv*Dt;
    s.r += dr*Dt;
    s.yaw += s.r*Dt;
    if (s.yaw > 180.0*Rad) s.yaw -= 360.0*Rad;
    if (s.yaw < -180.0*Rad) s.yaw += 360.0*Rad;
    s.x += Dt*speedX(s,0,0);
    s.y += Dt*speedY(s,0,0);
    hullMotion(s);
    if (s.voyage) return;
    if (std::abs(s.x)>83.0 || s.y < -65.0) s.phase = Outside;
    if (s.time >= Limit) s.phase = Timeout;
}
// Tutorial replays ordinary controls and never writes kinematics or result.
inline void demoInput(State& s)
{
    if (s.phase != Sailing) return;
    s.helm = s.time >= 8.0 && s.time < 14.0 ? -1.0 : 0.0;
    s.portCmd = s.time >= 20.0 && s.time < 26.0 ? -0.6 : 0.0;
    s.stbdCmd = s.portCmd;
    if (s.time >= 26.0) sendLines(s);
}
// Voyage mode uses +x north / +y east with the same body axes and integrator.
// The positions are scenario starts in an approximate game map, never a pilot book.
inline void embark(State& s, int mode)
{
    s.voyage = mode;
    s.x = -295; s.y = -31; s.yaw = 156*Rad;
    if (mode==2) { s.x=-2270; s.y=-525; s.yaw=-120*Rad; }
    if (mode==3) { s.x=-11250; s.y=2010; s.yaw=141.5*Rad; }
    if (mode==4) { s.x=3900; s.y=-3400; s.yaw=0; }
    if (mode==5) { s.x=-455; s.y=-1460; s.yaw=160*Rad; }
    if (mode==6) { s.x=805; s.y=10770; s.yaw=-171*Rad; }
    if (mode==7) { s.x=960; s.y=-265; s.yaw=178*Rad; }
    s.u = mode==4 ? 0 : 3.2;
    s.portCmd = mode==4 ? 0 : 0.6;
    s.stbdCmd = s.portCmd;
    s.port = s.portCmd;
    s.stbd = s.stbdCmd;
}
inline double heading(const State& s)
{
    return s.yaw/Rad + (s.yaw<0 ? 360 : 0);
}
inline bool inArea(const Coast& m, double x, double y)
{
    return x>m.south && x<m.north && y>m.west && y<m.east;
}
inline bool wet(const Coast& m, double x, double y)
{
    if (!inArea(m,x,y)) return false;
    bool water=true;
    const int k=m.band(x);
    for (int i=0;i<m.count(k);++i)
    {
        const Shore& a=m.edge(k,i);
        if ((a.x>x)!=(a.toX>x) && y<a.y+(x-a.x)*(a.toY-a.y)/(a.toX-a.x)) water=!water;
    }
    return water;
}
inline void contact(State& s, const Coast& m)
{
    if (s.phase!=Sailing) return;
    for (int i=0;i<14;++i)
    {
        const int j=i%7;
        const double a=(j-3)*Length/6;
        const double b=(i<7 ? 1 : -1)*(j==6 ? .05 : j==5 || j==0 ? 2.65 : Beam*.5);
        const double x=pointX(s,a,b);
        const double y=pointY(s,a,b);
        if (!inArea(m,x,y)) { s.phase=Outside; return; }
        if (!wet(m,x,y)) { s.phase=Aground; return; }
    }
}
// Fictional sounder reading from shoreline proximity. No bathymetry in the dataset.
inline double echo(const State& s, const Coast& m)
{
    double d=500;
    for (int k=m.band(s.x)-4;k<=m.band(s.x)+4;++k)
    {
        for (int i=0;i<m.count(k);++i)
        {
            const Shore& a=m.edge(k,i);
            const double dx=a.toX-a.x;
            const double dy=a.toY-a.y;
            const double t=clampTo(((s.x-a.x)*dx+(s.y-a.y)*dy)/bigger(.01,dx*dx+dy*dy),0,1);
            const double r=norm2d(s.x-a.x-t*dx,s.y-a.y-t*dy);
            if (r<d) d=r;
        }
    }
    return 1.7+12*(1-std::exp(-d/112))+0.55*std::sin(s.x*.004);
}
// Fictional training targets in a generated exercise area. Fixed seeds reproduce a layout.
inline double unitHash(double seed, int i)
{
    return lcg(lcg(lcg(seed + 7919.0*(i+1))))/2147483647.0;
}
inline double targetX(const State& s, int i) { return s.areaX + (unitHash(s.areaSeed,2*i)-0.5)*2.0*s.areaHalf; }
inline double targetY(const State& s, int i) { return s.areaY + (unitHash(s.areaSeed,2*i+1)-0.5)*2.0*s.areaHalf; }
inline bool isFound(const State& s, int i) { return (s.found & (1<<i)) != 0; }
inline bool isCleared(const State& s, int i) { return (s.cleared & (1<<i)) != 0; }
inline int foundCount(const State& s)
{
    int n=0;
    for (int i=0;i<s.targets;++i) if (isFound(s,i)) n+=1;
    return n;
}
inline int clearedCount(const State& s)
{
    int n=0;
    for (int i=0;i<s.targets;++i) if (isCleared(s,i)) n+=1;
    return n;
}
inline double gunSway(const State& s) { return 0.25*s.roll; }
// Floating arcade targets. Horizontal aim only, no ballistic or damage simulation.
inline double markerX(int i) { return i==0 ? 3990 : i==1 ? 4020 : 4040; }
inline double markerY(int i) { return i==0 ? -3400 : i==1 ? -3433 : -3357; }
inline bool afloat(const State& s, int i) { return (s.hits & (1<<i))==0; }
inline int hitCount(const State& s) { return (s.hits&1)+((s.hits>>1)&1)+((s.hits>>2)&1); }
inline double mountX(const State& s) { return pointX(s,11.52,0); }
inline double mountY(const State& s) { return pointY(s,11.52,0); }
inline bool shoot(State& s)
{
    if (!s.voyage || s.coastalMode || s.phase!=Sailing || s.time<s.shotTime+.19) return false;
    s.shotTime=s.time;
    s.shots+=1;
    s.lastHit=0;
    const double dx=std::cos(s.yaw+s.aim+gunSway(s));
    const double dy=std::sin(s.yaw+s.aim+gunSway(s));
    double reach=205;
    int best=-1;
    for (int i=0;i<3;++i)
    {
        if (!afloat(s,i)) continue;
        const double x=markerX(i)-mountX(s);
        const double y=markerY(i)-mountY(s);
        const double along=dx*x+dy*y;
        if (along>3 && along<reach && std::abs(dy*x-dx*y)<3.5)
        {
            best=i;
            reach=along;
        }
    }
    // Surfaced fictional training targets share the same arcade aim rule.
    int training=-1;
    for (int i=0;i<s.targets;++i)
    {
        if (!isFound(s,i) || isCleared(s,i)) continue;
        const double x=targetX(s,i)-mountX(s);
        const double y=targetY(s,i)-mountY(s);
        const double along=dx*x+dy*y;
        if (along>3 && along<reach && std::abs(dy*x-dx*y)<3.0)
        {
            training=i;
            best=-1;
            reach=along;
        }
    }
    if (s.targets>0) s.trainingShots+=1;
    if (best>=0) { s.hits=s.hits | (1<<best); s.lastHit=1; }
    if (training>=0) { s.cleared=s.cleared | (1<<training); s.lastHit=2; s.clearTime=s.time; }
    s.flashX=mountX(s)+3*dx;
    s.flashY=mountY(s)+3*dy;
    s.splashX=mountX(s)+reach*dx;
    s.splashY=mountY(s)+reach*dy;
    return true;
}
// Abstract contact sweep. Fictional rules, no real procedure, equipment or parameters.
// Gear streams astern in a band 40-220 m behind the ship and 55 m to each side.
inline void toggleGear(State& s)
{
    if (s.coastalMode) return;
    if (!s.voyage || s.phase!=Sailing) return;
    if (s.gear==GearStowed) s.gear=GearDeploying;
    else s.gear=GearRecovering;
}
// Fictional acoustic and electromagnetic sweeps. Game rules only: a circular field astern of the
// ship reveals training targets. No real signatures, ranges, settings or procedures.
inline double fieldX(const State& s) { return pointX(s,s.gearType==1 ? -120.0 : -100.0,0.0); }
inline double fieldY(const State& s) { return pointY(s,s.gearType==1 ? -120.0 : -100.0,0.0); }
inline double fieldRadius(const State& s, double speed)
{
    const double calm = 1.0 - 0.06*s.sea*shelter(s);
    if (s.gearType==1) return (90.0 + 50.0*s.power)*calm*(speed>5.0 ? 0.5 : 1.0);
    return 160.0*calm*(speed>3.5 ? 0.5 : 1.0);
}
inline void reveal(State& s, double x, double y, double r)
{
    for (int i=0;i<s.targets;++i)
    {
        if (isFound(s,i)) continue;
        if (norm2d(targetX(s,i)-x,targetY(s,i)-y)<r) { s.found=s.found | (1<<i); s.foundTime=s.time; }
    }
}
// Electromagnetic: a pulse needs full charge; it recharges in 10 s.
inline bool pulse(State& s)
{
    if (s.gearType!=2 || s.gear!=GearStreamed || s.charge<1.0 || s.phase!=Sailing) return false;
    s.charge=0.0;
    s.pulseTime=s.time;
    reveal(s,fieldX(s),fieldY(s),fieldRadius(s,std::abs(s.u)));
    return true;
}
// Acoustic: power 1-3 widens the field. Power 2 holds its heat, 3 overheats in under a minute
// (a gear fault), 1 cools down.
inline void setPower(State& s, double level) { s.power=clampTo(std::floor(level+0.5),1.0,3.0); }
inline void fieldSweep(State& s, double speed)
{
    const bool live = s.gear==GearStreamed;
    s.sweepRange = live ? fieldRadius(s,speed) : 0.0;
    if (s.gearType==2) s.charge = live ? approach(s.charge,1.0,Dt/10.0) : 0.0;
    if (s.gearType!=1) return;
    s.heat = live ? s.heat+Dt*(0.004*s.power*s.power-0.016) : s.heat-Dt*0.05;
    s.heat = clampTo(s.heat,0.0,1.0);
    if (s.heat>=1.0 && live) { s.gear=GearFault; s.faults+=1; s.heat=0.6; }
    if (live && speed>=1.0) reveal(s,fieldX(s),fieldY(s),s.sweepRange);
}
inline void sweepTick(State& s)
{
    const double speed=std::abs(s.u);
    s.tension = s.gear==GearStowed ? 0.0 : s.gearOut*(std::pow(speed/4.8,2.0)
              + 0.9*std::abs(s.r)/(3.5*Rad) + 0.035*s.sea*shelter(s));
    if (s.gear==GearDeploying)
    {
        s.gearOut=approach(s.gearOut,1.0,Dt/20.0);
        if (s.gearOut>=1.0) s.gear=GearStreamed;
    }
    if (s.gear==GearRecovering)
    {
        s.gearOut=approach(s.gearOut,0.0,Dt/(s.strain>=1.0 ? 30.0 : 15.0));
        if (s.gearOut<=0.0) { s.gear=GearStowed; s.strain=0.0; }
    }
    if (s.gear==GearDeploying || s.gear==GearStreamed)
    {
        s.strain = s.tension>1.0 ? s.strain+Dt*0.6*(s.tension-1.0) : bigger(0.0,s.strain-Dt*0.05);
        if (s.strain>=1.0) { s.strain=1.0; s.gear=GearFault; s.faults+=1; }
    }
    s.maxStrain=bigger(s.maxStrain,s.strain);
    if (s.gearType!=0) { fieldSweep(s,speed); return; }
    if (s.gear!=GearStreamed || speed<1.0) return;
    const double c=std::cos(s.yaw);
    const double sn=std::sin(s.yaw);
    for (int i=0;i<s.targets;++i)
    {
        if (isFound(s,i)) continue;
        const double dx=targetX(s,i)-s.x;
        const double dy=targetY(s,i)-s.y;
        const double along=dx*c+dy*sn;
        const double side=-dx*sn+dy*c;
        if (along<-40.0 && along>-220.0 && std::abs(side)<55.0)
        {
            s.found=s.found | (1<<i);
            s.foundTime=s.time;
        }
    }
}
// Missions 1-5 and sandbox 6. Positions are game waypoints checked by Tests/voyage.cpp.
inline int checkpointCount(const State& s) { return s.mission==1 ? 4 : s.mission==2 ? 2 : s.mission==5 ? 1 : 0; }
inline double checkpointX(const State& s, int i)
{
    if (s.mission==1) return i==0 ? 1400.0 : i==1 ? 1300.0 : i==2 ? 390.0 : -2250.0;
    if (s.mission==2) return i==0 ? 390.0 : -870.0;
    return -530.0;
}
inline double checkpointY(const State& s, int i)
{
    if (s.mission==1) return i==0 ? 5200.0 : i==1 ? 600.0 : i==2 ? -250.0 : -498.0;
    if (s.mission==2) return i==0 ? -250.0 : 128.0;
    return 78.0;
}
inline double checkpointRange(const State& s, int i)
{
    return norm2d(s.x-checkpointX(s,i),s.y-checkpointY(s,i));
}
inline void startMission(State& s, int mission, int preset, double level, int count)
{
    embark(s, mission==1 ? 6 : mission==2 ? 7 : mission==3 || mission==4 ? 4 : mission==5 ? 1 : preset);
    s.mission=mission;
    s.step=0;
    if (mission==1) { s.x=1300; s.y=9800; s.yaw=-95*Rad; }
    if (mission==2) { s.x=2600; s.y=1600; s.yaw=-140*Rad; s.windFrom=-45*Rad; s.windGoal=s.windFrom; }
    if (mission==3 || mission==4) { s.x=3950; s.y=-2700; s.yaw=0; }
    if (mission==5) { s.x=-530; s.y=78; s.yaw=-23*Rad; }
    if (mission>=1 && mission<=5)
    {
        s.u=mission==1 || mission==2 ? 3.2 : 2.4;
        s.portCmd=mission==1 || mission==2 ? 0.6 : 0.4;
        s.stbdCmd=s.portCmd;
        s.port=s.portCmd;
        s.stbd=s.stbdCmd;
    }
    const double startSea = mission==1 ? 2.0 : mission==2 ? 2.0 : mission==3 ? 1.0 : mission==4 ? 6.0 : mission==5 ? 3.0 : level;
    s.sea=clampTo(startSea,0.0,10.0);
    s.seaGoal=s.sea;
    s.maxSea=s.sea;
    if (mission==2) { s.rampFrom=2.0; s.rampTo=8.0; s.rampTime=420.0; }
    s.targets = mission==3 || mission==5 ? 4 : mission==4 ? 5 : mission==6 ? count : 0;
    s.targets = s.targets<0 ? 0 : s.targets>MaxTargets ? MaxTargets : s.targets;
    s.areaSeed = 1000.0*mission + 37.0*s.targets + 11.0*std::floor(s.sea) + 1.0;
}
inline double missionProgress(const State& s)
{
    if (s.phase==Complete) return 1.0;
    const double sweep = s.targets>0 ? (foundCount(s)+clearedCount(s))/(2.0*s.targets) : 0.0;
    if (s.mission==1 || s.mission==2) return 1.0*s.step/checkpointCount(s);
    if (s.mission==5) return (s.step>=1 ? 0.2 : 0.0) + 0.6*sweep;
    return sweep;
}
inline void missionTick(State& s)
{
    if (!s.mission || s.phase!=Sailing) return;
    if (s.rampTime>0.0) s.seaGoal=s.rampFrom+(s.rampTo-s.rampFrom)*clampTo(s.time/s.rampTime,0.0,1.0);
    if (s.mission==1 || s.mission==2)
    {
        if (checkpointRange(s,s.step)<180.0) s.step+=1;
        if (s.step>=checkpointCount(s)) s.phase=Complete;
        return;
    }
    const bool done = s.targets>0 && clearedCount(s)==s.targets;
    if (s.mission==5)
    {
        if (s.step==0 && norm2d(s.x-s.areaX,s.y-s.areaY)<s.areaHalf+50.0) s.step=1;
        if (s.step==1 && done) s.step=2;
        if (s.step==2 && s.gear==GearStowed && checkpointRange(s,0)<180.0) s.phase=Complete;
        return;
    }
    // Campaign missions 7-9 (GameSim.h) decide their own end.
    if (done && s.mission<=6) s.phase=Complete;
}
inline void weatherShift(State& s)
{
    setWeather(s,s.seaGoal+6.0*nextRandom(s)-3.0+(seasonOf(s)==2 ? 0.8 : 0.0));
    setWind(s,s.windGoal+(nextRandom(s)-0.5)*80.0*Rad);
    s.nextWeather=s.time+75.0+60.0*nextRandom(s);
}
inline void voyageTick(State& s, const Coast& m, double aimStep, bool firing)
{
    if (s.phase!=Sailing) return;
    if (s.randomWeather && !s.rampTime && s.time>=s.nextWeather) weatherShift(s);
    s.aim=clampTo(s.aim+aimStep*Dt*24*Rad,-65*Rad,65*Rad);
    if (firing && !s.coastalMode) shoot(s);
    tick(s);
    s.dist+=Dt*sog(s);
    sweepTick(s);
    missionTick(s);
    s.coastStep=(s.coastStep+1)%6;
    if (s.coastStep==0) contact(s,m);
}
// END MODEL
}
