// Long play with the Singularity engine on the ship: several seeds, three kinds of player.
// The ship sails on autopilot; the Ghost proposes faults, Resonance diagnoses them, the player
// repairs them (or not). Checks fairness rules, diagnosis quality, reproducibility.
#include "../Source/Tralowiec207/ShipMind.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

using namespace Harbor;

static Coast m;
static int checks = 0;
#define CHECK(x) do { const bool ok_=(x); if (!ok_) { std::cout << "FAIL line " << __LINE__ << std::endl; } assert(ok_); ++checks; } while (0)

enum Player { Diligent = 0, Ignorer = 1, Curious = 2 };

struct Run
{
    Singularity g; Life l; State s; Bridge b;
    bool fair = true, bounded = true, caused = true, finite = true;
    double detected = 0, detectable = 0, maxBilge = 0, maxTemp = 0;
    std::vector<double> starts;
};

static void voyage(Run& r, double seed, int player, double seconds, double clockMinutes)
{
    embark(r.s,4); setWeather(r.s,3); r.s.sea = r.s.seaGoal; r.s.maxSea = r.s.sea;
    setClock(r.s,clockMinutes);
    initBridge(r.b,r.s);
    initMind(r.g,r.l,seed);
    r.s.yaw = 0; setCourseTo(r.b,0); r.b.autopilot = 1;
    telegraph(r.s,0,3); telegraph(r.s,1,3);
    double lastStarts = 0, nextLook = 0;
    const int steps = static_cast<int>(seconds*120);
    for (int k=0;k<steps;++k)
    {
        // Patrol box: north and south legs of 15 minutes on autopilot.
        if (k%(120*900)==0) setCourseTo(r.b,(k/(120*900))%2==0 ? 0.0 : Pi);
        voyageTick(r.s,m,0,false);
        bridgeTick(r.b,r.s,m);
        lifeTick(r.g,r.l,r.s,r.b,1.0/120);
        if (r.g.starts>lastStarts)
        {
            lastStarts = r.g.starts;
            const int c = static_cast<int>(r.g.lastChoice);
            r.caused = r.caused && r.g.need[c]>0;
            r.starts.push_back(c);
        }
        r.fair = r.fair && activeCount(r.g)<=2;
        for (int q=0;q<ShipKinds;++q) r.bounded = r.bounded && r.g.severity[q]>=0 && r.g.severity[q]<=1;
        for (int d=0;d<Dims;++d) r.bounded = r.bounded && r.g.intent[d]>=0 && r.g.intent[d]<=1;
        r.finite = r.finite && std::isfinite(r.s.x) && std::isfinite(r.s.y) && std::isfinite(r.b.tempPort);
        r.maxBilge = std::max(r.maxBilge,r.l.bilge);
        r.maxTemp = std::max(r.maxTemp,std::max(r.b.tempPort,r.b.tempStbd));
        // Players act once a second.
        if (k%120!=0) continue;
        const double t = r.g.time;
        for (int room=RoomEngine;room<=RoomTech;++room)
        {
            const int f = faultIn(r.g,room);
            if (f<0) continue;
            if (player==Diligent && r.g.seen[f]>0 && t-r.g.seen[f]>45) startRepair(r.g,r.l,room);
            if (player==Curious && t>=nextLook) { inspectRoom(r.g,room); if (t-r.g.started[f]>300) startRepair(r.g,r.l,room); }
        }
        if (player==Curious && t>=nextLook) nextLook = t+120;
    }
}

static void detection(Run& r)
{
    // For faults that an instrument channel shows: was it detected while active?
    const int n = static_cast<int>(sgClamp(r.g.busCount,0,BusSize));
    for (int i=0;i<n;++i)
    {
        const int j = busIndex(r.g,i);
        const int k = static_cast<int>(r.g.busKind[j]);
        if (r.g.busWhat[j]!=BusStart || k==FaultLamp || k==FaultHiss) continue;
        if (r.g.busTime[j]>r.g.time-240) continue;    // too recent to judge
        r.detectable += 1;
        if (busHas(r.g,BusSymptom,k)) r.detected += 1;
    }
}

int main()
{
    std::ifstream input("Content/Data/Swina.nav",std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)),{});
    CHECK(m.load(bytes.data(),int(bytes.size())));

    const double seeds[] = {1, 7, 2027, 31337};
    double detected = 0, detectable = 0, repaired = 0, faded = 0, startsAll = 0;
    double orderD = 0, orderI = 0, stabD = 0, stabI = 0;
    std::vector<std::vector<double>> sequences;
    for (double seed : seeds)
        for (int player=Diligent;player<=Curious;++player)
        {
            Run r;
            voyage(r,seed,player,3600,seed==31337 ? 22*60 : 18*60);   // one night voyage
            CHECK(r.fair); CHECK(r.bounded); CHECK(r.caused); CHECK(r.finite);
            CHECK(r.s.phase==Sailing);                       // no forced end, never aground on the way
            CHECK(r.maxBilge<=0.8+1e-12);
            CHECK(r.maxTemp<62+30+25+16+1);
            CHECK(r.g.decisions>=110 && r.g.decisions<=121);  // one decision every 30 s after the quiet start
            CHECK(r.g.starts>=2);
            detection(r);
            detected += r.detected; detectable += r.detectable;
            repaired += r.l.repaired; faded += r.g.fadedCount; startsAll += r.g.starts;
            if (player==Diligent) { CHECK(r.l.repaired>=1); orderD += r.g.intent[Order]; stabD += r.g.intent[Stabilisation]; sequences.push_back(r.starts); }
            if (player==Ignorer) { CHECK(r.l.repaired==0 && r.g.resolvedCount==0); orderI += r.g.intent[Order]; stabI += r.g.intent[Stabilisation]; }
            std::cout << "seed " << seed << " player " << player << ": " << r.g.starts << " faults, " << r.l.repaired << " repaired, "
                      << r.g.fadedCount << " faded, bilge max " << r.maxBilge << ", temp max " << r.maxTemp << ", order " << r.g.intent[Order]
                      << ", stab " << r.g.intent[Stabilisation] << ", kinds";
            for (double c : r.starts) std::cout << " " << c;
            std::cout << std::endl;
        }
    const double rate = detected/detectable;
    std::cout << "Resonance detected " << detected << " of " << detectable << " instrument-visible faults (" << rate << ")" << std::endl;
    CHECK(detectable>=8 && rate>=0.75);
    CHECK(orderI>orderD);                                // ignoring faults raises the Ghost's order
    CHECK(sequences[0]!=sequences[1] || sequences[1]!=sequences[2]);   // seeds change the story
    // Long play: three hours, one diligent and one ignoring player, then the rules still hold.
    for (int player=Diligent;player<=Ignorer;++player)
    {
        Run r; voyage(r,99,player,3*3600,20*60);
        CHECK(r.fair && r.bounded && r.caused && r.finite && r.s.phase==Sailing);
        std::cout << "3 h, player " << player << ": " << r.g.starts << " faults, " << r.l.repaired << " repaired, " << r.g.decisions << " decisions, distance "
                  << std::hypot(r.s.x-3900,r.s.y+3400)/1852 << " NM" << std::endl;
        if (player==Diligent) CHECK(r.g.starts>=30);
    }
    // Same seed, same story, bit for bit.
    {
        Run a, b2;
        voyage(a,2027,Diligent,1200,18*60); voyage(b2,2027,Diligent,1200,18*60);
        CHECK(a.starts==b2.starts && a.g.seed==b2.g.seed && a.s.x==b2.s.x && a.g.busCount==b2.g.busCount);
    }
    // Parity line for the JS check: 20 minutes, diligent, seed 2027.
    Run p; voyage(p,2027,Diligent,1200,18*60);
    std::cout << "OK  " << checks << " Singularity ship checks, " << startsAll << " faults, " << repaired << " repaired, " << faded << " faded" << std::endl;
    std::cout.precision(17);
    std::cout << "SHIPMIND " << p.g.seed << " " << p.g.starts << " " << p.l.repaired << " " << p.g.busCount << " " << p.s.x << " " << p.s.y
              << " " << p.b.tempPort << " " << p.l.bilge << " " << p.s.fog << " " << p.g.intent[Chaos] << " " << p.g.suspect[FaultFuelFilter] << std::endl;
    return 0;
}
