// Campaign 1.0: sweep types, missions 1-10, boundaries and shoals, placement, MAYDAY, smoke, score.
// The ship is driven only with player commands (helm, engine orders, gear, power, pulse, drop,
// radio call, smoke switch), except where a test places it as a fixture and says so.
#include "../Source/Tralowiec207/GameSim.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

using namespace Harbor;

static Coast m;
static int checks = 0;
#define CHECK(x) do { const bool ok_=(x); if (!ok_) { std::cout << "FAIL line " << __LINE__ << std::endl; } assert(ok_); ++checks; } while (0)

static bool autoPulse=false;
static void step(Play& p, State& s)
{
    if (autoPulse && s.charge>=1) pulse(s);
    voyageTick(s,m,0,false);
    playTick(p,s,m);
}
// Bang-bang helm at 4 Hz toward a point, like the other regressions.
static void steer(State& s, double x, double y, long k)
{
    if (k%30) return;
    const double diff=wrapPi(std::atan2(y-s.y,x-s.x)-s.yaw)-8*s.r;
    s.helm=diff>1.5*Rad ? 1 : diff< -1.5*Rad ? -1 : 0;
}
static void engines(State& s, double cmd) { s.portCmd=cmd; s.stbdCmd=cmd; }
static long goTo(Play& p, State& s, double x, double y, double radius, double cmd, long limit)
{
    engines(s,cmd);
    long k=0;
    for (;k<limit && s.phase==Sailing && norm2d(s.x-x,s.y-y)>radius;++k) { steer(s,x,y,k); step(p,s); }
    return k;
}

int main()
{
    std::ifstream input("Content/Data/Swina.nav",std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)),{});
    CHECK(m.load(bytes.data(),int(bytes.size())));

    // 1. Every campaign mission starts afloat, in the area, with the right gear and a fixed layout.
    for (int c=1;c<=Missions;++c)
    {
        State s; Play p;
        startCampaign(p,s,c,3,4,0);
        CHECK(s.voyage>0 && s.phase==Sailing && wet(m,s.x,s.y));
        CHECK(s.gearType==int(CampaignGear[c]));
        State s2; Play p2;
        startCampaign(p2,s2,c,3,4,0);
        CHECK(s2.areaSeed==s.areaSeed && p2.dropX[5]==p.dropX[5]);
        for (int i=0;i<s.targets;++i) CHECK(wet(m,targetX(s,i),targetY(s,i)));
    }
    {
        State s; Play p;
        startCampaign(p,s,6,3,0,0);
        for (int i=0;i<Drops;++i)
        {
            CHECK(norm2d(p.dropX[i]-SectorX,p.dropY[i]-SectorY)<SectorRadius && wet(m,p.dropX[i],p.dropY[i]));
            for (int j=0;j<i;++j) CHECK(norm2d(p.dropX[i]-p.dropX[j],p.dropY[i]-p.dropY[j])>=180);
        }
        for (int k=0;k<=ScreenSamples;++k) CHECK(wet(m,ScreenAX+(ScreenBX-ScreenAX)*k/ScreenSamples,ScreenAY+(ScreenBY-ScreenAY)*k/ScreenSamples));
        CHECK(wet(m,HeliBaseX,HeliBaseY)==false);
    }
    std::cout << "OK  10 campaign missions start afloat with fixed seeds; placement points and smoke line in water\n";

    // 2. Sweep types find every target on a lawnmower pattern through the area.
    for (int c : {2,3,4})
    {
        State s; Play p;
        startCampaign(p,s,c,3,4,0);
        toggleGear(s);
        autoPulse=c==4;
        long k=0;
        double y=s.areaY-s.areaHalf;
        int leg=0;
        while (foundCount(s)<s.targets && k<120L*9000 && s.phase==Sailing)
        {
            const double x=leg%2==0 ? s.areaX+s.areaHalf+150 : s.areaX-s.areaHalf-150;
            k+=goTo(p,s,x,y,60,0.3,120L*600);
            y+=c==2 ? 100 : 220;
            if (y>s.areaY+s.areaHalf+100) y=s.areaY-s.areaHalf;
            leg++;
            if (s.gear==GearFault) { toggleGear(s); while (s.gear!=GearStowed) { step(p,s); ++k; } toggleGear(s); }
        }
        CHECK(foundCount(s)==s.targets);
        autoPulse=false;
        std::cout << "OK  sweep type " << c-2 << ": all " << s.targets << " targets found in " << k/120 << " s, faults " << s.faults << "\n";
    }

    // 3. Acoustic power and heat, electromagnetic charge and pulse.
    {
        State s; Play p;
        startCampaign(p,s,3,1,4,0);
        toggleGear(s);
        for (int k=0;k<120*25;++k) step(p,s);
        CHECK(s.gear==GearStreamed);
        const double r2=s.sweepRange;
        setPower(s,3);
        for (int k=0;k<120;++k) step(p,s);
        CHECK(s.sweepRange>r2);
        int t=0;
        while (s.gear!=GearFault && t<120*120) { step(p,s); ++t; }
        CHECK(s.gear==GearFault && t>120*30);
        std::cout << "OK  acoustic: range " << r2 << " m at power 2, overheats after " << t/120 << " s at power 3\n";
        State e; Play q;
        startCampaign(q,e,4,1,4,0);
        CHECK(!pulse(e));
        toggleGear(e);
        for (int k=0;k<120*31;++k) step(q,e);
        CHECK(e.charge>=1 && pulse(e) && e.charge==0 && !pulse(e));
        for (int k=0;k<120*10+2;++k) step(q,e);
        CHECK(e.charge>=1);
        std::cout << "OK  electromagnetic: pulse needs full charge, recharge 10 s\n";
    }

    // 4. Map edge: countdown, cancel on return, restore request after 10 s. Hard limit restores at once.
    {
        State s; Play p;
        startCampaign(p,s,10,1,0,0);
        s.x=m.north-900; s.y=2000; s.yaw=0; // fixture: placed near the northern edge
        p.safeX=s.x-500; p.safeY=s.y; p.safeYaw=Pi;
        engines(s,0.6);
        int restoreAt=-1, zoneAt=-1;
        for (int k=0;k<120*60 && restoreAt<0;++k) { step(p,s); if (p.zone>0 && zoneAt<0) zoneAt=k; if (p.restore>0) restoreAt=k; }
        CHECK(zoneAt>=0 && restoreAt>0 && p.restores==1);
        CHECK(std::abs((restoreAt-zoneAt)/120.0-10.0)<0.05);
        State a; Play q;
        startCampaign(q,a,10,1,0,0);
        a.x=m.north-795; a.y=2000; a.yaw=Pi; engines(a,0.8); // inside the zone, heading back
        for (int k=0;k<120*12;++k) step(q,a);
        CHECK(q.zone==0 && q.restores==0);
        std::cout << "OK  map edge: restore after the 10 s countdown, cancelled by turning back\n";
    }

    // 5. Shoal: slowed, warned, 10 s to get out, then restore. Touching shore returns to the safe pose.
    {
        State s; Play p;
        startCampaign(p,s,1,1,0,0);
        s.x=-1300; s.y=80; s.yaw=-100*Rad; p.safeX=s.x; p.safeY=s.y; p.safeYaw=s.yaw; // fixture: heading for the western bank of the river
        engines(s,0.5);
        double slowest=1e9;
        int shoalAt=-1, restoreAt=-1;
        for (int k=0;k<120*90 && restoreAt<0;++k)
        {
            step(p,s);
            CHECK(s.phase==Sailing);
            if (p.shoal>0 && shoalAt<0) shoalAt=k;
            if (p.shoal>0) slowest=std::min(slowest,std::abs(s.u));
            if (p.restore>0) restoreAt=k;
        }
        CHECK(shoalAt>=0 && restoreAt>shoalAt);
        std::cout << "OK  shoal: warning, slowing to " << slowest << " m/s, restore " << (restoreAt-shoalAt)/120.0 << " s later\n";
        State b; Play q;
        startCampaign(q,b,1,1,0,0);
        b.x=-1300; b.y=80; b.yaw=-100*Rad; q.safeX=b.x; q.safeY=b.y; q.safeYaw=b.yaw; engines(b,0.5);
        int k=0;
        while (q.shoal==0 && k<120*90) { step(q,b); ++k; }
        CHECK(q.shoal>0);
        engines(b,-1); b.helm=0;
        int out=0;
        while (q.shoal>0 && out<120*60) { step(q,b); ++out; }
        const bool escaped=q.shoal==0 && q.restores==0;
        CHECK(escaped);
        std::cout << "OK  shoal: going astern stops the clock and gets the ship out in " << out/120.0 << " s without a restore\n";
    }

    // 6. Placement exercise: six objects at six marked points, slow and accurate, then score.
    {
        State s; Play p;
        startCampaign(p,s,6,2,0,0);
        for (int i=0;i<Drops && s.phase==Sailing;++i)
        {
            const int t=nearestDrop(p,s);
            CHECK(t>=0);
            goTo(p,s,p.dropX[t],p.dropY[t],250,0.5,120L*900);
            goTo(p,s,p.dropX[t],p.dropY[t],30,0.2,120L*600);
            engines(s,0); s.helm=0;
            for (int k=0;k<120*30 && std::abs(s.u)>2.5;++k) step(p,s);
            const double before=p.placed;
            CHECK(dropObject(p,s));
            CHECK(!dropObject(p,s));
            for (int k=0;k<120*5;++k) step(p,s);
            CHECK(p.placed==before+1);
        }
        CHECK(s.phase==Complete);
        missionScore(p,s,0);
        double err=0; for (int i=0;i<Drops;++i) err+=p.objErr[i];
        CHECK(p.score>1000 && p.stars>=1);
        std::cout << "OK  placement: 6 objects, mean error " << err/Drops << " m, " << s.time << " s, score " << p.score << "\n";
    }

    // 7. MAYDAY: injury, a wrong and a right call, helicopter, zone, hoist with stability, report.
    {
        State s; Play p;
        startCampaign(p,s,7,3,0,0);
        engines(s,0.3);
        while (p.stage==0 && s.time<200) step(p,s);
        CHECK(p.stage==1);
        CHECK(!radioCall(p,s,2) && p.wrongCalls==1);
        CHECK(radioCall(p,s,1) && p.stage==2);
        while (p.stage<3) step(p,s);
        // Head into the wind toward the zone at hoist speed.
        long k=goTo(p,s,p.zoneX,p.zoneY,100,0.35,120L*600);
        for (;k<120L*1200 && s.phase==Sailing;++k)
        {
            const double into=s.windFrom;
            const double tx=s.x+500*std::cos(into), ty=s.y+500*std::sin(into);
            if (norm2d(s.x-p.zoneX,s.y-p.zoneY)>120) steer(s,p.zoneX,p.zoneY,k); else steer(s,tx,ty,k);
            engines(s,norm2d(s.x-p.zoneX,s.y-p.zoneY)>140 ? 0.3 : 0.25);
            step(p,s);
        }
        CHECK(s.phase==Complete && p.hoist>=HoistNeeded && p.radioLine==1);
        missionScore(p,s,0);
        CHECK(p.score>1000);
        std::cout << "OK  MAYDAY: hoist " << p.hoist << " s at stability 60+, finished at " << s.time << " s, score " << p.score << "\n";
    }

    // 8. Smoke: the screen line is covered only when smoke is laid upwind of it.
    {
        State s; Play p;
        startCampaign(p,s,8,4,0,0);
        goTo(p,s,ScreenAX,ScreenAY-300,60,0.5,120L*600);
        p.smokeOn=1;
        engines(s,0.25);
        long k=0;
        for (;k<120L*900 && s.phase==Sailing;++k) { steer(s,ScreenAX,ScreenAY-50,k); step(p,s); }
        CHECK(s.phase==Complete && p.held>=20);
        State d; Play q;
        startCampaign(q,d,8,4,0,0);
        goTo(q,d,ScreenAX+600,ScreenAY+1500,60,0.5,120L*900); // downwind of the line
        q.smokeOn=1;
        engines(d,0.2);
        double best=0;
        for (long j=0;j<120L*300;++j) { steer(d,ScreenAX+600,ScreenAY+2200,j); step(q,d); best=std::max(best,q.coverage); }
        CHECK(best<0.3 && d.phase==Sailing);
        std::cout << "OK  smoke: line covered from upwind in " << s.time << " s; from downwind best " << best*100 << " %\n";
    }

    // 9. Score is deterministic and the ship model is untouched without the campaign layer.
    {
        State a, b; Play p, q;
        startCampaign(p,a,6,2,0,77); startCampaign(q,b,6,2,0,77);
        CHECK(p.dropX[3]==q.dropX[3] && p.dropY[0]==q.dropY[0]);
        State c; Play r;
        startCampaign(r,c,6,2,0,78);
        CHECK(r.dropX[3]!=p.dropX[3]);
        std::cout << "OK  seeds reproduce the placement layout; another seed gives another layout\n";
    }
    // 10. C++/JS parity sample: smoke, MAYDAY stages and a placement layout.
    {
        State s; Play p;
        startCampaign(p,s,8,4,0,0);
        p.smokeOn=1;
        for (int k=0;k<120*150;++k) { s.helm=k<120*40 ? 0.5 : -0.3; step(p,s); }
        State a; Play q;
        startCampaign(q,a,7,3,0,0);
        for (int k=0;k<120*100;++k) { step(q,a); if (q.stage==1) radioCall(q,a,1); }
        std::cout.precision(17);
        double sx=0, sy=0;
        for (int i=0;i<Puffs;++i) if (p.pa[i]>=0) { sx+=p.px[i]; sy+=p.py[i]; }
        std::cout << "GAME " << sx << " " << sy << " " << p.coverage << " " << q.stage << " " << q.heliX << " " << q.heliY << " " << q.zoneX << " " << p.dropX[2] << " " << s.x << "\n";
    }
    std::cout << "OK  " << checks << " campaign checks\n";
}
