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
    const double air = -sn*(0.0-speedX(s,0,0)) + c*(s.wind-speedY(s,0,0));
    const double windLoad = 0.5*1.225*108.0*signedSq(air);
    fy += windLoad;
    mz += 1.8*windLoad;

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
            const double rest = approach(bow ? s.bowRest : s.sternRest,target,0.16*Dt);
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
        s.held = calm && aligned && s.hauling>3.0 ? s.held+Dt : 0.0;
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
// Floating arcade targets. Horizontal aim only, no ballistic or damage simulation.
inline double markerX(int i) { return i==0 ? 3990 : i==1 ? 4020 : 4040; }
inline double markerY(int i) { return i==0 ? -3400 : i==1 ? -3433 : -3357; }
inline bool afloat(const State& s, int i) { return (s.hits & (1<<i))==0; }
inline int hitCount(const State& s) { return (s.hits&1)+((s.hits>>1)&1)+((s.hits>>2)&1); }
inline double mountX(const State& s) { return pointX(s,11.52,0); }
inline double mountY(const State& s) { return pointY(s,11.52,0); }
inline bool shoot(State& s)
{
    if (!s.voyage || s.phase!=Sailing || s.time<s.shotTime+.19) return false;
    s.shotTime=s.time;
    s.shots+=1;
    s.lastHit=0;
    const double dx=std::cos(s.yaw+s.aim);
    const double dy=std::sin(s.yaw+s.aim);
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
    if (best>=0) { s.hits=s.hits | (1<<best); s.lastHit=1; }
    s.flashX=mountX(s)+3*dx;
    s.flashY=mountY(s)+3*dy;
    s.splashX=mountX(s)+reach*dx;
    s.splashY=mountY(s)+reach*dy;
    return true;
}
inline void voyageTick(State& s, const Coast& m, int aimStep, bool firing)
{
    if (s.phase!=Sailing) return;
    s.aim=clampTo(s.aim+aimStep*Dt*24*Rad,-65*Rad,65*Rad);
    if (firing) shoot(s);
    tick(s);
    s.coastStep=(s.coastStep+1)%6;
    if (s.coastStep==0) contact(s,m);
}
// END MODEL
}
