#pragma once
// Systemic world around the ship: seabirds and civilian traffic.
// Shared by Unreal and the browser. Tools/build_preview.py converts the part between the
// WORLD markers to JavaScript with the same rules as HarborSim.h, plus fixed-size double arrays
// in struct World and constexpr double tables. Tests/world.cpp checks it, Tests/check.py checks
// C++ against JS.
//
// Nothing here feeds back into the ship dynamics, missions or scores: voyageTick() is unchanged,
// so every 0.2-0.4 regression stays identical. The world reads the ship, weather, light and gun,
// and reports events (contacts, horn signals, flushed birds) for the HUD, audio and report.
// Positions in metres, X north, Y east, yaw clockwise from north, like the voyage.
#include "HarborSim.h"

namespace Harbor
{
// BEGIN WORLD
constexpr int MaxBirds = 48;
constexpr int Flocks = 3;
constexpr int MaxCivil = 6;
constexpr double WorldDt = 4.0/120.0;

// Civilian routes: polylines through water checked by Tests/world.cpp against Swina.nav.
// 0 passenger ferry, 1 city ferry across the Świna, 2 and 5 yachts, 3 fishing boat, 4 tour boat.
constexpr double RouteX[] = {-2250,-1950,-1510,-870,-530,-92,390,1400,4000,9000,16000,
    -1650,-1650,
    -1190,-530,390,1400,2600,1500,805,
    -870,-92,390,1400,5000,
    -530,390,1400,1200,450,
    -1510,-530,390,1400,6000,8000};
constexpr double RouteY[] = {-498,-215,5,128,78,-132,-250,-300,-600,-1000,-1500,
    -180,280,
    102,78,-250,-300,1500,5000,10000,
    128,-132,-250,-300,4000,
    78,-250,-300,5000,10552,
    5,78,-250,-300,-500,2000};
constexpr double RouteStart[] = {0,11,13,20,25,30};
constexpr double RouteCount[] = {11,2,7,5,5,6};
// Cruise speed m/s, hull length m, turn rate deg/s.
constexpr double CivilSpeed[] = {8.5,2.4,3.4,4.2,5.5,3.2};
constexpr double CivilLength[] = {150,45,11,17,32,9};
constexpr double CivilTurn[] = {2.0,6.0,9.0,7.0,5.0,9.0};
// Flock homes and shore roosts (land points next to water).
constexpr double FlockX[] = {-700,1200,-2100};
constexpr double FlockY[] = {-500,900,-300};
constexpr double RoostX[] = {-800,-1500,-1900};
constexpr double RoostY[] = {-150,-300,300};

struct World
{
    double seed = 7207;
    double step = 0;
    double lastShot = -1;
    double flushed = 0;
    double contacts = 0;
    double horns = 0;
    double warnings = 0;
    double bx[MaxBirds] = {};
    double by[MaxBirds] = {};
    double bz[MaxBirds] = {};
    double bvx[MaxBirds] = {};
    double bvy[MaxBirds] = {};
    double bvz[MaxBirds] = {};
    double bmode[MaxBirds] = {};
    double bflap[MaxBirds] = {};
    double bflock[MaxBirds] = {};
    double fmode[Flocks] = {};
    double ftimer[Flocks] = {};
    double fpanic[Flocks] = {};
    double fcx[Flocks] = {};
    double fcy[Flocks] = {};
    double cx[MaxCivil] = {};
    double cy[MaxCivil] = {};
    double cyaw[MaxCivil] = {};
    double cu[MaxCivil] = {};
    double cleg[MaxCivil] = {};
    double cdir[MaxCivil] = {};
    double cwait[MaxCivil] = {};
    double cgive[MaxCivil] = {};
    double ctouch[MaxCivil] = {};
    double chorn[MaxCivil] = {};
};

inline double wrapPi(double a) { return a - 2.0*Pi*std::floor((a+Pi)/(2.0*Pi)); }
inline double worldRandom(World& w)
{
    w.seed = lcg(w.seed);
    return w.seed/2147483647.0;
}
inline double routeX(int k, double leg) { return RouteX[static_cast<int>(RouteStart[k]+leg)]; }
inline double routeY(int k, double leg) { return RouteY[static_cast<int>(RouteStart[k]+leg)]; }
inline bool isNight(const State& s) { return sunElevation(s.clock,s.day) < -6.0*Rad; }

// Leisure craft stay in port in bad weather, fog or at night. The fishing boat keeps its own hours.
inline int visibleGulls(const State& s, int quality)
{
    const int k=seasonOf(s);
    const int limit=quality<=0 ? 12 : quality==1 ? 26 : MaxBirds;
    return k==3 ? limit/3 : k==2 ? 2*limit/3 : k==0 ? limit : 5*limit/6;
}
inline int beachCount(const State& s, int quality)
{
    const int k=seasonOf(s);
    if (k==3 || sunElevation(s.clock,s.day)<3*Rad || s.sea>=6 || s.fog>0.6) return 0;
    const double visitors=k==1 ? 1.0 : k==0 ? 0.45 : 0.16;
    return static_cast<int>((quality<=0 ? 18 : quality==1 ? 42 : 84)*visitors*(1.0-rainOf(s)));
}
inline double gullInterval(const State& s)
{
    const int k=seasonOf(s);
    return k==0 ? 2.0 : k==1 ? 3.5 : k==2 ? 5.0 : 8.0;
}
inline bool civilSails(const State& s, int k)
{
    const double hour = s.clock/60.0;
    if (k==0) return s.sea < 9.5;
    if (k==1) return s.sea < 8.0;
    if (k==3) return s.sea < 7.0 && (hour >= 3.0 && hour < 13.0);
    return seasonOf(s)!=3 && s.sea < 5.0 && s.fog < 0.4 && !isNight(s);
}

inline void initWorld(World& w, const State& s)
{
    w.step = 0; w.lastShot = s.shotTime; w.flushed = 0; w.contacts = 0; w.horns = 0; w.warnings = 0;
    for (int f=0;f<Flocks;++f) { w.fmode[f] = 0; w.ftimer[f] = 40 + 60*worldRandom(w); }
    for (int i=0;i<MaxBirds;++i)
    {
        const int f = i<16 ? 0 : i<32 ? 1 : 2;
        const double a = 2.0*Pi*worldRandom(w);
        const double r = 30*worldRandom(w);
        w.bflock[i] = f;
        w.bx[i] = FlockX[f] + r*std::cos(a);
        w.by[i] = FlockY[f] + r*std::sin(a);
        w.bz[i] = 12 + 10*worldRandom(w);
        w.bvx[i] = 10*std::cos(a+1.6);
        w.bvy[i] = 10*std::sin(a+1.6);
        w.bflap[i] = 6.0*worldRandom(w);
    }
    for (int k=0;k<MaxCivil;++k)
    {
        const double count = RouteCount[k];
        const double leg = k==1 ? 0 : std::floor((count-1)*worldRandom(w));
        const double t = worldRandom(w);
        const double ax = routeX(k,leg), ay = routeY(k,leg);
        const double bx = routeX(k,leg+1), by = routeY(k,leg+1);
        w.cx[k] = ax + (bx-ax)*t;
        w.cy[k] = ay + (by-ay)*t;
        w.cyaw[k] = std::atan2(by-ay,bx-ax);
        w.cleg[k] = leg+1;
        w.cdir[k] = 1;
        w.cu[k] = civilSails(s,k) ? CivilSpeed[k] : 0;
    }
}

inline void birdsTick(World& w, const State& s)
{
    const double h = WorldDt;
    const bool night = isNight(s);
    const double gx = windX(s), gy = windY(s);
    const double moving = std::abs(s.u) > 1.0 ? 1.0 : 0.0;
    // A shot frightens every flock within 900 m of the ship.
    const bool shot = s.shotTime != w.lastShot && s.shotTime > 0;
    w.lastShot = s.shotTime;
    for (int f=0;f<Flocks;++f) { w.fcx[f]=0; w.fcy[f]=0; }
    for (int i=0;i<MaxBirds;++i) { const int f = static_cast<int>(w.bflock[i]); w.fcx[f] += w.bx[i]/16.0; w.fcy[f] += w.by[i]/16.0; }
    for (int f=0;f<Flocks;++f)
    {
        const double d = norm2d(w.fcx[f]-s.x,w.fcy[f]-s.y);
        if (shot && d < 900) { w.fpanic[f] = 1; w.fmode[f] = 0; }
        w.fpanic[f] = bigger(0.0,w.fpanic[f]-0.05*h);
        w.ftimer[f] -= h;
        // Calm days: a flock settles on the water for a while, then takes off again.
        if (w.ftimer[f] <= 0)
        {
            w.fmode[f] = w.fmode[f]==0 && s.sea < 4 && !night && w.fpanic[f]==0 ? 1 : 0;
            w.ftimer[f] = (w.fmode[f]==1 ? 60 : 90) + 90*worldRandom(w);
        }
    }
    for (int i=0;i<MaxBirds;++i)
    {
        const int f = static_cast<int>(w.bflock[i]);
        // Goal: roost at night or in a gale, follow a working or slow ship, otherwise circle home.
        double tx = (s.coastalMode==1 && f==0 ? -540 : FlockX[f]) + 260*std::cos(0.021*s.time + 2.1*f);
        double ty = (s.coastalMode==1 && f==0 ? -1350 : FlockY[f]) + 260*std::sin(0.021*s.time + 2.1*f);
        double tz = 18;
        double carryX = 0, carryY = 0;
        const bool roost = night || s.sea >= 8;
        const double ship = norm2d(w.fcx[f]-s.x,w.fcy[f]-s.y);
        if (roost) { tx = RoostX[f]; ty = RoostY[f]; tz = 2; }
        else if (moving>0 && (s.gearOut>0.05 || std::abs(s.u)<4.5) && ship<1500 && w.fpanic[f]==0)
        {
            // Over the wake just astern, each bird with its own slot so the flock hangs around the stern.
            const double slot = 8*std::sin(0.17*s.time + 1.3*i);
            tx = pointX(s,-24-12*std::cos(0.7*i),slot); ty = pointY(s,-24-12*std::cos(0.7*i),slot); tz = 10 + 4*std::sin(0.3*s.time+i);
            carryX = speedX(s,0,0); carryY = speedY(s,0,0);
        }
        // With spare room over a quiet coast, a few birds leave the flock, then rejoin.
        // No individual route scripts, just an offset to the current moving goal.
        if (s.coastalMode && !roost && w.fmode[f]==0 && w.fpanic[f]==0 && i%13==0)
        {
            const double arc=s.time*.038+2.4*i;
            const double gap=95*clampTo(1.0-s.sea*.12,0.0,1.0);
            tx+=gap*std::cos(arc); ty+=gap*std::sin(arc);
        }
        if (w.bmode[i] >= 1)
        {
            // Sitting on the water or on the shore. Flushed by the ship within 120 m, by a shot,
            // by the flock taking off, or at dawn.
            const double gap = norm2d(w.bx[i]-s.x,w.by[i]-s.y);
            const bool lift = gap < 120 || w.fpanic[f] > 0 || (w.bmode[i]==1 && w.fmode[f]==0) || (w.bmode[i]==2 && !roost);
            if (lift)
            {
                if (gap < 120) { w.flushed += 1; w.fpanic[f] = bigger(w.fpanic[f],0.35); w.fmode[f] = 0; }
                w.bmode[i] = 0;
                w.bvz[i] = 3.5;
                w.bvx[i] = (w.bx[i]-s.x)/bigger(gap,1.0)*9;
                w.bvy[i] = (w.by[i]-s.y)/bigger(gap,1.0)*9;
            }
            else
            {
                w.bx[i] += 0.15*gx*h;
                w.by[i] += 0.15*gy*h;
                w.bz[i] = w.bmode[i]==1 ? waveAt(s,w.bx[i],w.by[i]) + 0.15 : 2.0;
                continue;
            }
        }
        if (w.fmode[f]==1 && !roost) tz = 0;
        // Flocking: separation, alignment and cohesion with flock mates within 30 m.
        double sx=0, sy=0, sz=0, ax=0, ay=0, mx=0, my=0, mz=0, n=0;
        for (int j=0;j<MaxBirds;++j)
        {
            if (j==i || w.bflock[j]!=w.bflock[i] || w.bmode[j]>=1) continue;
            const double dx = w.bx[j]-w.bx[i], dy = w.by[j]-w.by[i], dz = w.bz[j]-w.bz[i];
            const double d2 = dx*dx+dy*dy+dz*dz;
            if (d2 > 900) continue;
            if (d2 < 16) { sx -= dx/(d2+0.5); sy -= dy/(d2+0.5); sz -= dz/(d2+0.5); }
            ax += w.bvx[j]; ay += w.bvy[j];
            mx += dx; my += dy; mz += dz; n += 1;
        }
        double fx = 6*sx, fy = 6*sy, fz = 6*sz;
        if (n > 0) { fx += 0.35*(ax/n-w.bvx[i]) + 0.04*mx/n; fy += 0.35*(ay/n-w.bvy[i]) + 0.04*my/n; fz += 0.04*mz/n; }
        const double gxv = tx-w.bx[i], gyv = ty-w.by[i];
        const double gd = bigger(norm2d(gxv,gyv),1.0);
        // Seek with arrival: steer toward a desired velocity that slows gap the goal and matches
        // the ship when following it. Gulls cannot hover, so they circle the goal at minimum speed.
        const double want = bigger(0.0,gd-10)*0.18 < 12 ? bigger(0.0,gd-10)*0.18 : 12;
        const double calm = 1.0 - w.fpanic[f];
        fx += 0.9*calm*(carryX + want*gxv/gd - w.bvx[i]);
        fy += 0.9*calm*(carryY + want*gyv/gd - w.bvy[i]);
        fz += 0.25*(tz-w.bz[i]) - 0.6*w.bvz[i];
        // Panic: away from the ship and up.
        if (w.fpanic[f] > 0)
        {
            const double px = w.bx[i]-s.x, py = w.by[i]-s.y, pd = bigger(norm2d(px,py),1.0);
            fx += 14*w.fpanic[f]*px/pd; fy += 14*w.fpanic[f]*py/pd; fz += 3.0*w.fpanic[f];
        }
        w.bvx[i] += fx*h; w.bvy[i] += fy*h; w.bvz[i] = clampTo(w.bvz[i]+fz*h,-4.0,5.0);
        const double v = norm2d(w.bvx[i],w.bvy[i]);
        const double top = 13 + 8*w.fpanic[f];
        const double low = 7;
        const double k = v > top ? top/v : v < low ? low/bigger(v,0.1) : 1.0;
        w.bvx[i] *= k; w.bvy[i] *= k;
        // Air speed is the bird's own; the wind carries it over the ground.
        w.bx[i] += (w.bvx[i] + 0.55*gx)*h;
        w.by[i] += (w.bvy[i] + 0.55*gy)*h;
        w.bz[i] += w.bvz[i]*h;
        const double surface = waveAt(s,w.bx[i],w.by[i]) + 0.4;
        if (w.bz[i] < surface) { w.bz[i] = surface; w.bvz[i] = bigger(w.bvz[i],0.0); }
        w.bz[i] = clampTo(w.bz[i],surface,60.0);
        // Land: on the water with the flock, or on the roost.
        if (tz <= 0 && w.bz[i] < surface+0.6 && gd < 120) { w.bmode[i] = 1; w.bvx[i]=0; w.bvy[i]=0; w.bvz[i]=0; }
        if (roost && gd < 25 && w.bz[i] < 4) { w.bmode[i] = 2; w.bvx[i]=0; w.bvy[i]=0; w.bvz[i]=0; }
        // Wing beats: flapping to climb or at low air speed, gliding otherwise.
        const double flapping = w.bvz[i] > 0.6 || v < 9 || w.fpanic[f] > 0.2 ? 1.0 : 0.25;
        w.bflap[i] += h*(2.0*Pi*3.2*flapping);
        if (w.bflap[i] > 2.0*Pi) w.bflap[i] -= 2.0*Pi;
    }
}

inline void civilTick(World& w, const State& s, const Coast& m)
{
    const double h = WorldDt;
    const double vis = visibility(s);
    for (int k=0;k<MaxCivil;++k)
    {
        const double count = RouteCount[k];
        const bool sails = civilSails(s,k);
        // Leisure craft that may not sail head back to the first point of their route and wait.
        if (!sails && w.cdir[k] > 0 && w.cleg[k] > 0 && w.cwait[k] <= 0 && k!=0 && k!=1) { w.cdir[k] = -1; w.cleg[k] = bigger(0.0,w.cleg[k]-1); w.cwait[k] = 0; }
        const double leg = w.cleg[k];
        const double tx = routeX(k,leg), ty = routeY(k,leg);
        const double dx = tx-w.cx[k], dy = ty-w.cy[k];
        const double dist = norm2d(dx,dy);
        double want = std::atan2(dy,dx);
        double speed = CivilSpeed[k];
        if (vis < 2000) speed *= 0.6;
        if (vis < 800) speed *= 0.6;
        // Slow down for the waypoint so small craft do not orbit it.
        speed *= clampTo(dist/(4.0*CivilLength[k]+40.0),0.3,1.0);
        // Waiting at the ends of a route, and in port while it may not sail.
        if (w.cwait[k] > 0)
        {
            w.cwait[k] -= h;
            speed = 0;
        }
        else if (dist < 25)
        {
            const double next = leg + w.cdir[k];
            if (next < 0 || next >= count)
            {
                w.cdir[k] = -w.cdir[k];
                w.cwait[k] = k==1 ? 60 : k==3 && next >= count ? 1800 : 240;
                if (!sails) w.cwait[k] = 600;
            }
            else w.cleg[k] = next;
            if (!sails && leg==0) w.cwait[k] = 600;
        }
        // Give way to the ship: turn to starboard and slow down when it is ahead and close.
        const double px = s.x-w.cx[k], py = s.y-w.cy[k];
        const double range = norm2d(px,py);
        const double bearing = wrapPi(std::atan2(py,px)-w.cyaw[k]);
        // Hysteresis: start giving way inside 320 m and 70 deg, stop beyond 480 m or 110 deg.
        const double give = w.cgive[k] > 0 ? (range < 480 && std::abs(bearing) < 110*Rad ? 1.0 : 0.0)
                                           : (range < 320 && std::abs(bearing) < 70*Rad ? 1.0 : 0.0);
        if (give > 0 && w.cgive[k]==0) w.warnings += 1;
        w.cgive[k] = give;
        if (give > 0) { want = w.cyaw[k] + 35*Rad; speed *= 0.5; }
        // Five short blasts when the ship stays very close, a long blast every 2 min in fog.
        w.chorn[k] = bigger(0.0,w.chorn[k]-h);
        if (w.chorn[k]==0 && w.cu[k] > 0.5 && ((give > 0 && range < 160) || vis < 1000))
        {
            w.horns += 1;
            w.chorn[k] = vis < 1000 ? 120 : 30;
        }
        const double turn = clampTo(wrapPi(want-w.cyaw[k]),-CivilTurn[k]*Rad*h,CivilTurn[k]*Rad*h);
        w.cyaw[k] = wrapPi(w.cyaw[k]+turn);
        w.cu[k] = approach(w.cu[k],speed,(k==0 ? 0.08 : 0.35)*h);
        const double nx = w.cx[k] + w.cu[k]*std::cos(w.cyaw[k])*h;
        const double ny = w.cy[k] + w.cu[k]*std::sin(w.cyaw[k])*h;
        // Never steer onto land: hold position and turn toward the route instead.
        if (wet(m,nx,ny)) { w.cx[k] = nx; w.cy[k] = ny; }
        else { w.cu[k] = 0; w.cyaw[k] = wrapPi(w.cyaw[k]+clampTo(wrapPi(std::atan2(dy,dx)-w.cyaw[k]),-0.05,0.05)); }
        // Contact with the ship: counted once per encounter.
        const double touch = range < 0.5*(CivilLength[k]+Length)*0.55 ? 1.0 : 0.0;
        if (touch > 0 && w.ctouch[k]==0) w.contacts += 1;
        w.ctouch[k] = touch;
    }
}

// Call once per model step during a voyage. The world advances every fourth step (30 Hz).
inline void worldTick(World& w, const State& s, const Coast& m)
{
    if (!s.voyage) return;
    w.step += 1;
    if (w.step < 4) return;
    w.step = 0;
    birdsTick(w,s);
    civilTick(w,s,m);
}
// END WORLD
}
