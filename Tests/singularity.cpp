// HAURATRONS SINGULARITY ENGINE, generic core: Resonance, Ghost, bus, seed and diagnostics.
// Synthetic signals only; the ship adapter is tested in Tests/shipmind.cpp.
#include "../Source/Tralowiec207/SingularityCore.h"
#include <cassert>
#include <iostream>

using namespace Hauratrons;

static int checks = 0;
#define CHECK(x) do { const bool ok_=(x); if (!ok_) { std::cout << "FAIL line " << __LINE__ << std::endl; } assert(ok_); ++checks; } while (0)

static void catalogue(Singularity& g)
{
    // 0: discovery-leaning, 1: chaos-leaning, 2: survival-leaning.
    defineKind(g,0,300,200,0.01); setProfile(g,0,Discovery,1); setProfile(g,0,Uncertainty,.6); setSignature(g,0,2,1);
    defineKind(g,1,300,0,0.005); setProfile(g,1,Chaos,1); setProfile(g,1,Survival,.4); setSignature(g,1,3,1);
    defineKind(g,2,300,0,0.002); setProfile(g,2,Survival,1); setSignature(g,2,4,-1);
}

int main()
{
    // 1. Seeds: same seed, same sequence; different seeds differ.
    {
        Singularity a, b, c; initCore(a,42); initCore(b,42); initCore(c,43);
        bool same = true, differ = false, inside = true;
        for (int i=0;i<1000;++i) { const double x = sgRandom(a); same = same && x==sgRandom(b); differ = differ || x!=sgRandom(c); inside = inside && x>0 && x<1; }
        CHECK(same); CHECK(differ); CHECK(inside);
    }
    // 2. Resonance: trend, forecast, dependency, independence.
    {
        Singularity g; initCore(g,7); g.nextDecision = 1e9;
        double noise = 0;
        for (int t=0;t<150*120;++t)
        {
            const double s = t/120.0;
            noise = sgRandom(g)-0.5;
            observe(g,0,0.1*s);
            observe(g,1,0.2*s+0.05*noise);
            observe(g,2,noise);
            coreTick(g,1.0/120);
        }
        CHECK(std::abs(g.slope[0]-0.1)<1e-6);
        CHECK(std::abs(g.forecast[0]-(g.current[0]+6.0))<0.2);
        CHECK(dependency(g,0,1)>0.99);
        CHECK(std::abs(dependency(g,0,2))<0.3);
        CHECK(dependency(g,1,0)==dependency(g,0,1));
    }
    // 3. Anomaly and forecast warning.
    {
        Singularity g; initCore(g,9); g.nextDecision = 1e9; g.limitHigh[5] = 100;
        for (int t=0;t<100*120;++t) { observe(g,5,50+sgRandom(g)); coreTick(g,1.0/120); }
        CHECK(std::abs(g.z[5])<3);
        for (int t=0;t<5*120;++t) { observe(g,5,70); coreTick(g,1.0/120); }
        CHECK(g.z[5]>3);
        for (int t=0;t<30*120;++t) { observe(g,5,86+(t/120.0)); coreTick(g,1.0/120); }
        CHECK(busHas(g,BusForecast,105));
    }
    // 4. Ghost: preconditions, intent fit, maximum active, gap, cooldown, idle.
    {
        Singularity g; initCore(g,11); catalogue(g);
        g.time = 1000; g.need[0] = g.need[1] = g.need[2] = 0;
        CHECK(ghostDecide(g)==-1);                  // no cause, no event
        g.need[0] = g.need[1] = g.need[2] = 1;
        g.intent[Stabilisation] = 0; g.intent[Discovery] = 1;
        // adapt() moves intent slowly, so the strong discovery lean survives one decision.
        const int k = ghostDecide(g);
        CHECK(k==0 || g.lastChoice==-1);
        CHECK(g.decisions==2);
        // Force-start two kinds through decisions spaced by the gap.
        Singularity h; initCore(h,12); catalogue(h); h.need[0]=h.need[1]=h.need[2]=1;
        int started = 0;
        bool bounded = true;
        for (int t=0;t<3600*120;++t)
        {
            for (int d=0;d<Dims;++d) h.intent[d] = d==Stabilisation ? 0 : 1;
            coreTick(h,1.0/120);
            bounded = bounded && activeCount(h)<=2;
            for (int q=0;q<h.kinds;++q) bounded = bounded && h.severity[q]>=0 && h.severity[q]<=1;
            if (h.lastStart==h.time) ++started;
        }
        CHECK(bounded);
        CHECK(started>=2);
        // Starts never closer than the gap.
        double last = -1e9; bool spaced = true;
        for (int i=static_cast<int>(sgClamp(h.busCount,0,BusSize))-1;i>=0;--i)
        { const int j = busIndex(h,i); if (h.busWhat[j]==BusStart) { spaced = spaced && h.busTime[j]-last>=h.gap-1e-9; last = h.busTime[j]; } }
        CHECK(spaced);
        // Idle when the Ghost leans to stability and nothing fits well.
        Singularity s; initCore(s,13); catalogue(s); s.time = 1000; s.need[0]=s.need[1]=s.need[2]=0.01;
        for (int d=0;d<Dims;++d) s.intent[d] = 0;
        s.intent[Stabilisation] = 1;
        CHECK(ghostDecide(s)==-1 && s.idleUtility>0);
        for (int q=0;q<3;++q) CHECK(s.util[q]>=0);   // diagnostics kept for every eligible kind
    }
    // 5. Lifecycle: symptom detection, investigation, resolution, fading, cooldown.
    {
        Singularity g; initCore(g,21); catalogue(g); g.nextDecision = 1e9;
        g.time = 500; g.need[1] = 1; g.intent[Stabilisation] = 0; g.intent[Chaos] = 1;
        g.need[0] = 0; g.need[2] = 0;
        // Make sure kind 1 is chosen: only one eligible.
        int k = -1;
        for (int tries=0;tries<20 && k<0;++tries) { g.lastStart = -1e9; k = ghostDecide(g); }
        CHECK(k==1);
        for (int t=0;t<200*120;++t) { observe(g,3,10+30*g.severity[1]); coreTick(g,1.0/120); }
        CHECK(busHas(g,BusSymptom,1) && g.suspect[1]>0.6);
        investigate(g,1); CHECK(g.investigatedCount==1 && busHas(g,BusInvestigated,1));
        CHECK(resolve(g,1) && g.severity[1]==0 && !resolve(g,1));
        CHECK(responseTime(g)>190 && responseTime(g)<210);
        CHECK(!eligible(g,1));
        g.time += 301; CHECK(eligible(g,1));
        // Kind 0 fades by itself after its duration.
        Singularity f; initCore(f,22); catalogue(f); f.nextDecision = 1e9; f.time = 500; f.need[0]=1;
        f.intent[Stabilisation]=0; f.intent[Discovery]=1;
        int j = -1; for (int tries=0;tries<20 && j<0;++tries) { f.lastStart=-1e9; j = ghostDecide(f); }
        CHECK(j==0);
        for (int t=0;t<400*120;++t) coreTick(f,1.0/120);
        CHECK(f.severity[0]==0 && f.fadedCount==1 && busHas(f,BusFaded,0));
    }
    // 6. Feedback: quick responders and ignorers drive the intent apart, within bounds.
    {
        Singularity a, b; initCore(a,31); initCore(b,31);
        a.starts = 10; a.resolvedCount = 10; a.responseSum = 10*60; a.investigatedCount = 9; a.time = b.time = 4000; a.lastStart = b.lastStart = 3500;
        b.starts = 10; b.fadedCount = 10;
        for (int i=0;i<50;++i) { adapt(a); adapt(b); }
        CHECK(a.intent[Discovery]>b.intent[Discovery]+0.3);
        CHECK(b.intent[Order]>a.intent[Order]+0.3);
        CHECK(a.intent[Chaos]>b.intent[Chaos]);
        for (int d=0;d<Dims;++d) CHECK(a.intent[d]>=0 && a.intent[d]<=1 && b.intent[d]>=0 && b.intent[d]<=1);
    }
    // Parity line for the JS check.
    Singularity g; initCore(g,2027); catalogue(g); g.need[0]=g.need[1]=g.need[2]=1;
    for (int t=0;t<3000*120;++t)
    {
        observe(g,2,5+20*g.severity[0]+sgRandom(g)); observe(g,3,g.severity[1]*40); observe(g,4,30-20*g.severity[2]);
        coreTick(g,1.0/120);
        if (g.seen[1]>0 && g.time-g.seen[1]>60) resolve(g,1);
    }
    std::cout << "OK  Singularity core: " << checks << " checks" << std::endl;
    std::cout.precision(17);
    std::cout << "SINGULARITY " << g.seed << " " << g.starts << " " << g.resolvedCount << " " << g.fadedCount << " " << g.busCount
              << " " << g.intent[Chaos] << " " << g.intent[Stabilisation] << " " << g.suspect[0] << " " << g.z[2] << " " << dependency(g,2,4) << std::endl;
    return 0;
}
