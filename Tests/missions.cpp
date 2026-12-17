// Weather, fictional sweep, training targets and missions. Version 0.3.
// Like Tests/voyage.cpp, the autopilot here may only use the player's commands:
// helm, engine orders, gear toggle, traverse and trigger. It never writes kinematics.
#include "../Source/Tralowiec207/HarborSim.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

using namespace Harbor;

static Coast m;
static int checks = 0;
#define CHECK(x) do { if (!(x)) { std::cout << std::flush; } assert(x); ++checks; } while (0)

static bool finite(const State& s)
{
    return std::isfinite(s.x) && std::isfinite(s.y) && std::isfinite(s.yaw) && std::isfinite(s.u)
        && std::isfinite(s.v) && std::isfinite(s.r) && std::isfinite(s.roll) && std::isfinite(s.pitch)
        && std::isfinite(s.heave);
}
static double angleTo(const State& s, double x, double y)
{
    return std::remainder(std::atan2(y-s.y,x-s.x)-s.yaw,2*Pi);
}
// Same bang-bang helm as the 0.2 voyage regression, at 4 Hz.
static void steer(State& s, double x, double y, int k)
{
    if (k%30) return;
    const double diff=angleTo(s,x,y)-8*s.r;
    s.helm=diff>1.5*Rad ? 1 : diff< -1.5*Rad ? -1 : 0;
}
// Follow a list of waypoints. Returns ticks used.
static long follow(State& s, const std::vector<std::pair<double,double>>& route, double radius, long limit)
{
    std::size_t next=0;
    long k=0;
    for (; k<limit && s.phase==Sailing && next<route.size(); ++k)
    {
        if (norm2d(route[next].first-s.x,route[next].second-s.y)<radius) { ++next; continue; }
        steer(s,route[next].first,route[next].second,int(k));
        voyageTick(s,m,0,false);
        CHECK(finite(s));
    }
    return k;
}
static std::vector<std::pair<double,double>> trail(int from, int to)
{
    std::vector<std::pair<double,double>> r;
    if (from<=to) for (int i=from;i<=to;++i) r.push_back({m.trail[i].toX,m.trail[i].toY});
    else for (int i=from;i>=to;--i) r.push_back({m.trail[i].x,m.trail[i].y});
    return r;
}
static bool straightWet(double x0, double y0, double x1, double y1)
{
    const double n=norm2d(x1-x0,y1-y0);
    for (double t=0;t<=n;t+=10)
        if (!wet(m,x0+(x1-x0)*t/n,y0+(y1-y0)*t/n)) return false;
    return true;
}
// Pass over every unfound target, then engage every surfaced one with the gun.
static void sweepAndClear(State& s, long limit)
{
    long k=0;
    int stuck=0;
    while (k<limit && s.phase==Sailing && foundCount(s)<s.targets)
    {
        int best=-1;
        double bestRange=1e18;
        for (int i=0;i<s.targets;++i)
        {
            if (isFound(s,i)) continue;
            const double r=norm2d(targetX(s,i)-s.x,targetY(s,i)-s.y);
            if (r<bestRange) { bestRange=r; best=i; }
        }
        const double tx=targetX(s,best), ty=targetY(s,best);
        const double ux=(tx-s.x)/bestRange, uy=(ty-s.y)/bestRange;
        // A pass needs room to line up: back off if the target is close and off the bow.
        const double ax=bestRange<260 && std::abs(angleTo(s,tx,ty))>25*Rad ? s.x+(s.x-tx) : tx+260*ux;
        const double ay=bestRange<260 && std::abs(angleTo(s,tx,ty))>25*Rad ? s.y+(s.y-ty) : ty+260*uy;
        for (int j=0;j<120*20 && s.phase==Sailing && !isFound(s,best);++j,++k)
        {
            // Like a player: recover a faulted gear and stream it again.
            if (s.gear==GearFault || s.gear==GearStowed) toggleGear(s);
            steer(s,ax,ay,int(k));
            voyageTick(s,m,0,false);
        }
        if (++stuck>200) break;
    }
    CHECK(foundCount(s)==s.targets);
    // Slow down, aim with the traverse, fire within half a degree.
    order(s,-2,-2);
    while (k<limit && s.phase==Sailing && clearedCount(s)<s.targets)
    {
        int best=-1;
        double bestRange=1e18;
        for (int i=0;i<s.targets;++i)
        {
            if (isCleared(s,i)) continue;
            const double r=norm2d(targetX(s,i)-mountX(s),targetY(s,i)-mountY(s));
            if (r<bestRange) { bestRange=r; best=i; }
        }
        const double tx=targetX(s,best), ty=targetY(s,best);
        if (bestRange>150)
        {
            if (s.portCmd<0.39) order(s,1,1);
            steer(s,tx,ty,int(k));
            voyageTick(s,m,0,false);
            ++k;
            continue;
        }
        if (s.portCmd>0.01) neutral(s);
        s.helm=0;
        const double want=std::remainder(std::atan2(ty-mountY(s),tx-mountX(s))-s.yaw-gunSway(s),2*Pi);
        const double err=want-s.aim;
        const bool fire=std::abs(err)<0.5*Rad && std::abs(want)<64*Rad;
        voyageTick(s,m,err>0.25*Rad ? 1 : err< -0.25*Rad ? -1 : 0,fire);
        ++k;
        if (std::abs(want)>=64*Rad) { s.helm=want>0 ? 1 : -1; order(s,1,1); }
    }
    CHECK(clearedCount(s)==s.targets);
}

int main()
{
    std::ifstream input("Content/Data/Swina.nav",std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)),{});
    CHECK(m.load(bytes.data(),int(bytes.size())));

    // 1. Eleven weather states: monotonic, bounded and playable in open water.
    double lastWind=-1, lastWave=-1, lastVis=1e9;
    for (int level=0;level<=10;++level)
    {
        State s;
        embark(s,4);
        s.u=3.0; s.portCmd=s.stbdCmd=s.port=s.stbd=0.6;
        setWeather(s,level);
        s.sea=s.seaGoal;
        CHECK(windSpeed(s)>lastWind && waveHeight(s)>lastWave && visibility(s)<=lastVis);
        lastWind=windSpeed(s); lastWave=waveHeight(s); lastVis=visibility(s);
        double worstRoll=0, worstPitch=0, worstHeave=0, err=0;
        const double hold=s.yaw;
        for (int k=0;k<120*240;++k)
        {
            if (k%30==0)
            {
                const double d=std::remainder(hold-s.yaw,2*Pi)-8*s.r;
                s.helm=d>1.5*Rad ? 1 : d< -1.5*Rad ? -1 : 0;
            }
            voyageTick(s,m,0,false);
            CHECK(finite(s));
            if (k>120*60)
            {
                worstRoll=bigger(worstRoll,std::abs(s.roll));
                worstPitch=bigger(worstPitch,std::abs(s.pitch));
                worstHeave=bigger(worstHeave,std::abs(s.heave));
                err=bigger(err,std::abs(std::remainder(hold-s.yaw,2*Pi)));
            }
        }
        CHECK(s.phase==Sailing);
        CHECK(worstRoll<=22*Rad && worstPitch<=10*Rad && worstHeave<=0.5*waveHeight(s)+1e-9);
        // Playable: heading kept within 25 degrees in a 4 minute run at every level.
        CHECK(err<25*Rad);
        CHECK(level==0 ? worstRoll==0 && worstHeave==0 : worstRoll>0 && worstHeave>0);
        std::cout << "  level " << level << "  wind " << windSpeed(s) << " m/s  wave " << waveHeight(s)
                  << " m  roll " << worstRoll/Rad << "  pitch " << worstPitch/Rad << "  heading error " << err/Rad
                  << "  visibility " << visibility(s) << " m\n";
    }
    std::cout << "OK  11 weather levels: monotonic, bounded motion, heading held\n";
    for (double from : {0.0,180.0})
    {
        State s;
        embark(s,4);
        s.u=3.0; s.portCmd=s.stbdCmd=s.port=s.stbd=0.6;
        s.sea=s.seaGoal=10; s.windFrom=s.windGoal=from*Rad;
        double pitch=0, roll=0;
        for (int k=0;k<120*120;++k) { voyageTick(s,m,0,false); if (k>120*40) { pitch=bigger(pitch,std::abs(s.pitch)); roll=bigger(roll,std::abs(s.roll)); } }
        CHECK(pitch>2*Rad && pitch<=10*Rad);
        std::cout << "  level 10 " << (from==0 ? "head" : "following") << " sea: pitch " << pitch/Rad << " roll " << roll/Rad << "\n";
    }

    // 2. Smooth transitions and wind direction wrap.
    {
        State s;
        embark(s,4);
        setWeather(s,10);
        double prev=s.sea;
        int ticks=0;
        while (s.sea<10) { voyageTick(s,m,0,false); CHECK(s.sea-prev<=0.12*Dt+1e-12); prev=s.sea; ++ticks; }
        CHECK(std::abs(ticks*Dt-10/0.12)<0.1);
        setWind(s,170*Rad);
        s.windFrom=s.windGoal=170*Rad;
        setWind(s,-170*Rad);
        double from=s.windFrom;
        for (int k=0;k<120*6;++k)
        {
            voyageTick(s,m,0,false);
            const double turn=std::abs(std::remainder(s.windFrom-from,2*Pi));
            CHECK(turn<=4*Rad*Dt+1e-12);
            from=s.windFrom;
        }
        // Short way across 180 degrees, 20 degrees in 5 s.
        CHECK(std::abs(std::remainder(s.windFrom-(-170*Rad),2*Pi))<1e-9);
        setWeather(s,-4); CHECK(s.seaGoal==0);
        setWeather(s,14.6); CHECK(s.seaGoal==10);
        setWeather(s,3.5); CHECK(s.seaGoal==4);
    }
    std::cout << "OK  transitions limited to 0.12 level/s and 4 deg/s, wind wraps the short way\n";

    // 3. Fixed-seed random weather is reproducible and stays in range.
    {
        State a, b;
        embark(a,4); embark(b,4);
        a.randomWeather=b.randomWeather=1;
        a.seed=b.seed=4242;
        int changes=0;
        double goal=a.seaGoal;
        for (int k=0;k<120*900;++k)
        {
            voyageTick(a,m,0,false);
            voyageTick(b,m,0,false);
            CHECK(a.seaGoal>=0 && a.seaGoal<=10);
            if (a.seaGoal!=goal) { ++changes; goal=a.seaGoal; }
        }
        CHECK(changes>=3 && a.x==b.x && a.seaGoal==b.seaGoal && a.windFrom==b.windFrom && a.roll==b.roll);
    }
    std::cout << "OK  random weather with a fixed seed is reproducible\n";

    // 4. Long storm: no divergence.
    {
        State s;
        embark(s,4);
        s.portCmd=s.stbdCmd=1.0;
        s.sea=s.seaGoal=10;
        s.windFrom=s.windGoal=0;
        double fastest=0;
        for (int k=0;k<120*900 && s.phase==Sailing;++k)
        {
            s.helm=(k/(120*40))%2 ? 1 : -1;
            voyageTick(s,m,0,false);
            CHECK(finite(s));
            fastest=bigger(fastest,sog(s));
        }
        CHECK(fastest<12);
    }
    std::cout << "OK  15 minutes at level 10 with alternating full helm stays finite\n";

    // 5. Sweep gear states.
    {
        State s;
        CHECK((toggleGear(s),s.gear==GearStowed));
        embark(s,4);
        s.u=3.0; s.portCmd=s.stbdCmd=s.port=s.stbd=0.6;
        toggleGear(s);
        CHECK(s.gear==GearDeploying);
        int k=0;
        while (s.gear==GearDeploying) { voyageTick(s,m,0,false); ++k; }
        CHECK(s.gear==GearStreamed && std::abs(k*Dt-20)<0.05 && s.strain==0);
        toggleGear(s);
        k=0;
        while (s.gear==GearRecovering) { voyageTick(s,m,0,false); ++k; }
        CHECK(s.gear==GearStowed && s.gearOut==0 && std::abs(k*Dt-15)<0.05);
        // Overspeed with the gear out leads to a fault, then a slower recovery.
        toggleGear(s);
        s.portCmd=s.stbdCmd=1.0;
        for (k=0;k<120*240 && s.gear!=GearFault;++k) voyageTick(s,m,0,false);
        CHECK(s.gear==GearFault && s.faults==1 && s.strain==1.0 && s.maxStrain==1.0);
        const int found=s.found;
        for (k=0;k<120*10;++k) voyageTick(s,m,0,false);
        CHECK(s.gear==GearFault && s.found==found);
        toggleGear(s);
        CHECK(s.gear==GearRecovering);
        k=0;
        while (s.gear==GearRecovering) { voyageTick(s,m,0,false); ++k; }
        CHECK(s.gear==GearStowed && s.strain==0 && k*Dt>15.0);
    }
    std::cout << "OK  deploy 20 s, recover 15 s, overspeed fault, slower recovery after fault\n";

    // 6. Training targets and missions.
    for (int mission=1;mission<=5;++mission)
    {
        State s;
        startMission(s,mission,0,0,0);
        contact(s,m);
        CHECK(s.phase==Sailing && s.mission==mission && echo(s,m)>0);
        for (int i=0;i<s.targets;++i)
        {
            CHECK(wet(m,targetX(s,i),targetY(s,i)));
            CHECK(std::abs(targetX(s,i)-s.areaX)<=s.areaHalf && std::abs(targetY(s,i)-s.areaY)<=s.areaHalf);
            for (int j=0;j<i;++j) CHECK(norm2d(targetX(s,i)-targetX(s,j),targetY(s,i)-targetY(s,j))>1);
        }
        State again;
        startMission(again,mission,0,0,0);
        CHECK(again.targets==s.targets && (s.targets==0 || targetX(again,0)==targetX(s,0)));
    }
    // Unsurfaced targets cannot be hit, surfaced ones can, legacy floats are untouched.
    {
        State s;
        startMission(s,3,0,0,0);
        const double tx=targetX(s,0), ty=targetY(s,0);
        neutral(s);
        CHECK(!shoot(s) || s.lastHit!=2);
        s.found=1;
        // Turn the mount towards the target using the traverse only.
        for (int k=0;k<120*6;++k)
        {
            const double want=std::remainder(std::atan2(ty-mountY(s),tx-mountX(s))-s.yaw-gunSway(s),2*Pi);
            const double err=want-s.aim;
            voyageTick(s,m,err>0.25*Rad ? 1 : err< -0.25*Rad ? -1 : 0,false);
        }
        CHECK(isCleared(s,0)==false);
        const double range=norm2d(tx-mountX(s),ty-mountY(s));
        if (range<200 && std::abs(s.aim)<64*Rad)
        {
            CHECK(shoot(s) && s.lastHit==2 && isCleared(s,0) && s.hits==0);
        }
    }
    std::cout << "OK  5 missions start afloat; targets wet, distinct, reproducible; hits need a surfaced target\n";

    // M1 and M2 waypoints are connected by open water.
    CHECK(straightWet(1300,9800,1400,5200) && straightWet(1400,5200,1300,600) && straightWet(1300,600,1400,-300));
    CHECK(straightWet(2600,1600,1400,-300) && straightWet(1400,-300,390,-250));
    {
        State s;
        startMission(s,1,0,0,0);
        auto route=std::vector<std::pair<double,double>>{{1400,5200},{1300,600},{1400,-300},{390,-250}};
        for (auto p : trail(1,9)) route.push_back(p);
        const long k=follow(s,route,120,120L*4000);
        CHECK(s.phase==Complete && s.step==4 && missionProgress(s)==1.0);
        std::cout << "OK  mission 1, coast to the city port in " << k*Dt << " s, distance " << s.dist << " m\n";
    }
    {
        State s;
        startMission(s,2,0,0,0);
        auto route=std::vector<std::pair<double,double>>{{1400,-300},{390,-250}};
        for (auto p : trail(1,5)) route.push_back(p);
        const long k=follow(s,route,120,120L*2400);
        CHECK(s.phase==Complete && s.maxSea>5 && s.seaGoal>5);
        std::cout << "OK  mission 2, deteriorating weather up to level " << s.maxSea << " in " << k*Dt << " s\n";
    }
    for (int mission : {3,4})
    {
        State s;
        startMission(s,mission,0,0,0);
        toggleGear(s);
        sweepAndClear(s,120L*7200);
        CHECK(s.phase==Complete && missionProgress(s)==1.0 && s.trainingShots>=s.targets);
        std::cout << "OK  mission " << mission << ", " << s.targets << " targets at level " << s.sea << ", "
                  << s.trainingShots << " shots, faults " << s.faults << ", " << s.time << " s\n";
    }
    {
        State s;
        startMission(s,5,0,0,0);
        auto out=trail(4,0);
        out.push_back({s.areaX-200,s.areaY});
        follow(s,out,120,120L*2400);
        CHECK(s.phase==Sailing && s.step==1);
        toggleGear(s);
        sweepAndClear(s,120L*7200);
        CHECK(s.step==2 && s.phase==Sailing);
        toggleGear(s);
        neutral(s);
        order(s,3,3);
        auto home=std::vector<std::pair<double,double>>{{1400,-300}};
        for (auto p : trail(0,4)) home.push_back(p);
        follow(s,home,120,120L*2400);
        CHECK(s.phase==Complete && s.gear==GearStowed && missionProgress(s)==1.0);
        std::cout << "OK  mission 5, sortie, sweep, gunnery and return in " << s.time << " s, " << s.dist << " m\n";
    }
    // A finished mission freezes the simulation like other terminal states.
    {
        State s;
        startMission(s,3,0,0,0);
        s.found=s.cleared=(1<<s.targets)-1;
        voyageTick(s,m,0,false);
        const State frozen=s;
        voyageTick(s,m,1,true);
        CHECK(s.phase==Complete && s.time==frozen.time && s.x==frozen.x && s.shots==frozen.shots);
        // Sandbox respects the requested count and its limits.
        State b;
        startMission(b,6,5,7,3);
        CHECK(b.voyage==5 && b.sea==7 && b.targets==3);
        startMission(b,6,2,0,99);
        CHECK(b.targets==MaxTargets);
    }
    // Harbor at level 0 keeps the 0.2 behaviour. The demo result is compared in Tests/sim.cpp.
    {
        State h;
        for (int k=0;k<120*30;++k) { demoInput(h); tick(h); }
        CHECK(h.roll==0 && h.pitch==0 && h.heave==0 && h.sea==0);
    }
    // 0.4: sea fog and solar position.
    {
        State s;
        embark(s,4);
        const double clear=visibility(s);
        setFog(s,1.5);
        CHECK(s.fog==1 && visibility(s)<0.02*clear && visibility(s)>0.01*clear);
        setFog(s,0);
        CHECK(visibility(s)==clear);
        // Midsummer noon about 59.5 deg, midwinter about 12.6 deg (90 - 53.92 +/- 23.44).
        double summer=-1, winter=-1;
        for (double t=0;t<1440;t+=1) { summer=bigger(summer,sunElevation(t,172)); winter=bigger(winter,sunElevation(t,355)); }
        CHECK(std::abs(summer/Rad-59.5)<0.6 && std::abs(winter/Rad-12.7)<0.6);
        // Sunrise and sunset by the game clock, checked against expected local times.
        auto cross=[](double day,bool rise){ for (double t=rise?0:1439;rise?t<1440:t>=0;t+=rise?1:-1) if (sunElevation(t,day)>-0.833*Rad) return t; return -1.0; };
        CHECK(cross(172,true)>3*60+50 && cross(172,true)<4*60+40);
        CHECK(cross(172,false)>21*60 && cross(172,false)<21*60+50);
        CHECK(cross(355,true)>7*60+50 && cross(355,true)<8*60+40);
        CHECK(cross(355,false)>15*60+20 && cross(355,false)<16*60+10);
        // Morning sun in the east, evening in the west.
        CHECK(sunAzimuth(7*60,172)>45*Rad && sunAzimuth(7*60,172)<135*Rad);
        CHECK(sunAzimuth(19*60,172)>225*Rad && sunAzimuth(19*60,172)<315*Rad);
        s.clockRun=1;
        setClock(s,1439.9);
        for (int k=0;k<120*12;++k) voyageTick(s,m,0,false);
        CHECK(s.clock>0.05 && s.clock<0.2);
        std::cout << "OK  sea fog, solar elevation " << summer/Rad << " / " << winter/Rad << " deg, sunrise "
                  << cross(172,true)/60 << " h and sunset " << cross(172,false)/60 << " h at midsummer, clock wraps\n";
    }
    std::cout << "OK  " << checks << " checks\n";

    // Parity sample for the browser build: mission 4 with gear and gunnery.
    State s;
    startMission(s,4,0,0,0);
    toggleGear(s);
    for (int i=0;i<120*90;++i)
    {
        s.helm=i<120*30 ? 0.6 : i<120*50 ? -1 : 0.2;
        if (i==120*60) setWind(s,30*Rad);
        if (i==120*70) setWeather(s,8);
        if (i==120*80) setFog(s,0.35);
        voyageTick(s,m,i%240<120 ? 1 : -1,i%97==0);
    }
    std::cout.precision(17);
    std::cout << "WEATHER " << s.x << " " << s.y << " " << s.yaw << " " << s.roll << " " << s.pitch << " "
              << s.heave << " " << s.sea << " " << s.windFrom << " " << s.strain << " " << s.gearOut << " "
              << s.shots << " " << s.dist << " " << sunElevation(1000.5,40) << " " << sunAzimuth(333.3,250)
              << " " << sunElevation(1234,355) << " " << visibility(s) << "\n";
}
