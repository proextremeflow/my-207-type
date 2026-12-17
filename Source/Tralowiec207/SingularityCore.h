#pragma once
// HAURATRONS SINGULARITY ENGINE: the generic core. Shared by Unreal and the browser.
// Tools/build_preview.py converts the SINGULARITY section to JavaScript.
//
// This file knows nothing about ships, Świnoujście or Unreal. A game feeds it observations
// (numbered channels), declares a catalogue of event kinds and reports what the player did.
// It can be moved to its own repository unchanged; the ship adapter is ShipMind.h.
//
// Parts:
//  - Resonance: observes channels once per second, keeps a history window, finds dependencies
//    between channels (correlation), forecasts each channel (linear trend), flags anomalies
//    (z-score) and ranks which event kinds explain the symptoms it sees.
//  - Ghost: a seven-dimensional intent (chaos, order, survival, discovery, isolation,
//    uncertainty, stabilisation) scores every eligible event kind with Utility AI. It only
//    proposes events through the bus. It cannot end the game, cannot change the rules of the
//    simulation and cannot punish: every event has a cause (a precondition the game reports),
//    bounded severity, symptoms and a way out (it fades or the player resolves it).
//  - Core: shared state, event bus with memory, intent adaptation from player feedback, a
//    seeded generator for reproducible runs and decision diagnostics.
//
// No language model or network. Deterministic: same seed and same inputs give the same run.
#include <cmath>

namespace Hauratrons
{
// BEGIN SINGULARITY
constexpr int Channels = 8;
constexpr int Horizon = 120;
constexpr int HistorySize = 960;
constexpr int Kinds = 12;
constexpr int Dims = 7;
constexpr int ProfileSize = 84;
constexpr int SignatureSize = 96;
constexpr int PairSize = 64;
constexpr int BusSize = 64;
// Intent dimensions.
constexpr int Chaos = 0;
constexpr int Order = 1;
constexpr int Survival = 2;
constexpr int Discovery = 3;
constexpr int Isolation = 4;
constexpr int Uncertainty = 5;
constexpr int Stabilisation = 6;
// Bus messages.
constexpr int BusStart = 1;
constexpr int BusSymptom = 2;
constexpr int BusInvestigated = 3;
constexpr int BusResolved = 4;
constexpr int BusFaded = 5;
constexpr int BusForecast = 6;
constexpr int BusIdle = 7;
constexpr double ForecastAhead = 60.0;
constexpr double DecisionEvery = 30.0;
constexpr double BaseTime = 300.0;

struct Singularity
{
    double seed = 1.0;
    double time = 0.0;
    double sampleClock = 0.0;
    double samples = 0.0;
    double head = 0.0;
    double current[Channels] = {};
    double hist[HistorySize] = {};
    double mean[Channels] = {};
    double sd[Channels] = {};
    double slope[Channels] = {};
    double forecast[Channels] = {};
    double z[Channels] = {};
    double baseMean[Channels] = {};
    double baseVar[Channels] = {};
    double last[Channels] = {};
    double limitHigh[Channels] = {};
    double dep[PairSize] = {};
    double kinds = 0.0;
    double profile[ProfileSize] = {};
    double signature[SignatureSize] = {};
    double cooldown[Kinds] = {};
    double duration[Kinds] = {};
    double growth[Kinds] = {};
    double need[Kinds] = {};
    double severity[Kinds] = {};
    double started[Kinds] = {};
    double ended[Kinds] = {};
    double seen[Kinds] = {};
    double investigated[Kinds] = {};
    double suspect[Kinds] = {};
    double util[Kinds] = {};
    double intent[Dims] = {};
    double maxActive = 2.0;
    double gap = 240.0;
    double quiet = 180.0;
    double nextDecision = 0.0;
    double lastStart = -1e9;
    double lastChoice = -1.0;
    double lastUtility = 0.0;
    double idleUtility = 0.0;
    double decisions = 0.0;
    double starts = 0.0;
    double resolvedCount = 0.0;
    double fadedCount = 0.0;
    double investigatedCount = 0.0;
    double responseSum = 0.0;
    double busKind[BusSize] = {};
    double busWhat[BusSize] = {};
    double busTime[BusSize] = {};
    double busHead = 0.0;
    double busCount = 0.0;
};

inline double sgClamp(double v, double lo, double hi) { return v<lo ? lo : (v>hi ? hi : v); }
inline double sgToward(double v, double to, double by) { return v + sgClamp(to-v,-by,by); }

// Park-Miller generator, exact in doubles in both C++ and JavaScript.
inline double sgRandom(Singularity& g)
{
    const double p = g.seed*16807.0;
    g.seed = p - std::floor(p/2147483647.0)*2147483647.0;
    return g.seed/2147483647.0;
}

inline void initCore(Singularity& g, double seed)
{
    g.seed = 1.0 + std::floor(std::abs(seed)) - std::floor(std::abs(seed)/2147483646.0)*2147483646.0;
    for (int d=0;d<Dims;++d) g.intent[d] = 0.5;
    g.intent[Chaos] = 0.3;
    g.intent[Stabilisation] = 0.6;
    for (int c=0;c<Channels;++c) g.limitHigh[c] = 1e9;
    for (int k=0;k<Kinds;++k) { g.ended[k] = -1e9; g.started[k] = -1e9; }
    g.nextDecision = g.quiet;
}

// Catalogue. A game calls these once after initCore.
inline void defineKind(Singularity& g, int k, double cooldown, double duration, double growth)
{
    g.cooldown[k] = cooldown; g.duration[k] = duration; g.growth[k] = growth;
    if (k+1>g.kinds) g.kinds = k+1;
}
inline void setProfile(Singularity& g, int k, int d, double v) { g.profile[k*Dims+d] = v; }
// Expected symptom: +1 the channel rises, -1 it falls, 0 unrelated.
inline void setSignature(Singularity& g, int k, int c, double v) { g.signature[k*Channels+c] = v; }

inline void post(Singularity& g, int what, int kind)
{
    const int i = static_cast<int>(g.busHead);
    g.busWhat[i] = what; g.busKind[i] = kind; g.busTime[i] = g.time;
    g.busHead = (i+1)%BusSize;
    g.busCount += 1;
}
// Message n back from the newest (0 = newest). Returns its kind; what and time via busWhatAt/busTimeAt.
inline int busIndex(const Singularity& g, int n) { return (static_cast<int>(g.busHead)-1-n+BusSize*2)%BusSize; }
inline bool busHas(const Singularity& g, int what, int kind)
{
    const int n = static_cast<int>(sgClamp(g.busCount,0,BusSize));
    for (int i=0;i<n;++i) { const int j = busIndex(g,i); if (g.busWhat[j]==what && g.busKind[j]==kind) return true; }
    return false;
}

inline void observe(Singularity& g, int c, double value) { g.current[c] = value; }
inline double sample(const Singularity& g, int c, int back)
{
    const int slot = (static_cast<int>(g.head)-1-back+Horizon*2)%Horizon;
    return g.hist[slot*Channels+c];
}
inline int filled(const Singularity& g) { return static_cast<int>(sgClamp(g.samples,0,Horizon)); }
inline double dependency(const Singularity& g, int a, int b) { return g.dep[a*Channels+b]; }

// Resonance, once per second.
inline void resonate(Singularity& g)
{
    const int slot = static_cast<int>(g.head);
    for (int c=0;c<Channels;++c) g.hist[slot*Channels+c] = g.current[c];
    g.head = (slot+1)%Horizon;
    g.samples += 1;
    // Slow baseline mean (time constant BaseTime seconds) against which a drift or a step stands
    // out. The scale is the second-to-second noise, so a slow drift does not hide itself.
    for (int c=0;c<Channels;++c)
    {
        const double x = g.current[c];
        if (g.samples==1) { g.baseMean[c] = x; g.baseVar[c] = 0.0; g.last[c] = x; }
        const double scale = std::sqrt(g.baseVar[c])+1e-3+0.02*std::abs(g.baseMean[c]);
        g.z[c] = g.samples<30 ? 0.0 : (x-g.baseMean[c])/scale;
        const double a = g.samples<BaseTime ? 1.0/g.samples : 1.0/BaseTime;
        const double step = x-g.last[c];
        g.baseMean[c] += a*(x-g.baseMean[c]);
        g.baseVar[c] += a*(0.5*step*step-g.baseVar[c]);
        g.last[c] = x;
    }
    const int n = filled(g);
    if (n<12) return;
    // Horizon statistics (display): the newest ten seconds are left out of mean and spread.
    const int base = n-10;
    for (int c=0;c<Channels;++c)
    {
        double sum = 0.0;
        for (int i=10;i<n;++i) sum += sample(g,c,i);
        const double m = sum/base;
        double v = 0.0;
        for (int i=10;i<n;++i) v += (sample(g,c,i)-m)*(sample(g,c,i)-m);
        g.mean[c] = m;
        g.sd[c] = std::sqrt(v/base);
        // Least-squares trend over the last 30 seconds, forecast ForecastAhead seconds on.
        const int w = n<30 ? n : 30;
        double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
        for (int i=0;i<w;++i) { const double t = -i; const double y = sample(g,c,i); sx += t; sy += y; sxx += t*t; sxy += t*y; }
        const double den = w*sxx-sx*sx;
        g.slope[c] = den!=0 ? (w*sxy-sx*sy)/den : 0.0;
        const double icpt = (sy-g.slope[c]*sx)/w;
        g.forecast[c] = icpt+g.slope[c]*ForecastAhead;
    }
    // Dependencies every ten samples: correlation of each pair over the window.
    if (static_cast<int>(g.samples)%10==0)
        for (int a=0;a<Channels;++a)
            for (int b=a+1;b<Channels;++b)
            {
                double ma = 0.0, mb = 0.0;
                for (int i=0;i<n;++i) { ma += sample(g,a,i); mb += sample(g,b,i); }
                ma /= n; mb /= n;
                double sab = 0.0, saa = 0.0, sbb = 0.0;
                for (int i=0;i<n;++i)
                {
                    const double da = sample(g,a,i)-ma, db = sample(g,b,i)-mb;
                    sab += da*db; saa += da*da; sbb += db*db;
                }
                const double r = (saa>1e-12 && sbb>1e-12) ? sab/std::sqrt(saa*sbb) : 0.0;
                g.dep[a*Channels+b] = r; g.dep[b*Channels+a] = r;
            }
    // Symptoms: how well each kind's signature explains the anomalies seen now.
    for (int k=0;k<g.kinds;++k)
    {
        double score = 0.0, used = 0.0;
        for (int c=0;c<Channels;++c)
        {
            const double s = g.signature[k*Channels+c];
            if (s==0) continue;
            used += 1;
            score += sgClamp(s*g.z[c]/3.0,-1.0,1.0);
        }
        g.suspect[k] = used>0 ? sgClamp(score/used,0.0,1.0) : 0.0;
        if (g.severity[k]>0 && g.seen[k]==0 && g.suspect[k]>0.6) { g.seen[k] = g.time; post(g,BusSymptom,k); }
    }
    // Forecast warnings: a channel already near its declared limit (85 %) and heading over it
    // within the forecast horizon. Start-up transients (first minute) are ignored.
    for (int c=0;c<Channels;++c)
        if (g.samples>=60 && g.current[c]>=0.85*g.limitHigh[c] && g.current[c]<g.limitHigh[c] && g.forecast[c]>=g.limitHigh[c] && g.slope[c]>0 && !busHas(g,BusForecast,100+c))
            post(g,BusForecast,100+c);
}

inline int activeCount(const Singularity& g)
{
    int n = 0;
    for (int k=0;k<g.kinds;++k) if (g.severity[k]>0) ++n;
    return n;
}
inline double faultLoad(const Singularity& g)
{
    double sum = 0.0;
    for (int k=0;k<g.kinds;++k) sum += g.severity[k];
    return sum;
}
inline double responseTime(const Singularity& g) { return g.resolvedCount>0 ? g.responseSum/g.resolvedCount : 0.0; }

// Intent adaptation from what the player has been doing. Bounded, slow, deterministic.
inline void adapt(Singularity& g)
{
    const double busy = sgClamp(faultLoad(g)/g.maxActive,0.0,1.0);
    const double quick = g.resolvedCount>0 ? sgClamp(1.0-responseTime(g)/600.0,0.0,1.0) : 0.5;
    const double curious = sgClamp(g.investigatedCount/(g.starts+1.0),0.0,1.0);
    const double ignored = sgClamp(g.fadedCount/(g.starts+1.0),0.0,1.0);
    const double calm = sgClamp((g.time-g.lastStart)/1800.0,0.0,1.0);
    const double r = 0.08;
    g.intent[Stabilisation] = sgToward(g.intent[Stabilisation],0.3+0.6*busy+0.2*ignored,r);
    g.intent[Chaos] = sgToward(g.intent[Chaos],sgClamp(0.15+0.45*quick*(1.0-busy)+0.3*calm,0.0,1.0),r);
    g.intent[Discovery] = sgToward(g.intent[Discovery],0.25+0.6*curious,r);
    g.intent[Uncertainty] = sgToward(g.intent[Uncertainty],0.2+0.5*quick*(1.0-busy),r);
    g.intent[Order] = sgToward(g.intent[Order],0.3+0.5*ignored,r);
    g.intent[Survival] = sgToward(g.intent[Survival],0.3+0.4*quick*(1.0-busy),r);
    g.intent[Isolation] = sgToward(g.intent[Isolation],0.2+0.4*calm*(1.0-busy),r);
    for (int d=0;d<Dims;++d) g.intent[d] = sgClamp(g.intent[d],0.0,1.0);
}

inline bool eligible(const Singularity& g, int k)
{
    return g.need[k]>0 && g.severity[k]==0 && g.time-g.ended[k]>=g.cooldown[k];
}

// Ghost: Utility AI over the catalogue. Returns the kind started, or -1 for no event.
inline int ghostDecide(Singularity& g)
{
    adapt(g);
    g.decisions += 1;
    g.lastChoice = -1; g.lastUtility = 0.0;
    double best = -1.0;
    int choice = -1;
    for (int k=0;k<g.kinds;++k)
    {
        g.util[k] = -1.0;
        if (!eligible(g,k)) continue;
        // Fit: the profile-weighted mean of the intent, so every kind is scored on the same 0-1 scale.
        double fit = 0.0, weight = 0.0;
        for (int d=0;d<Dims;++d) { fit += g.intent[d]*g.profile[k*Dims+d]; weight += g.profile[k*Dims+d]; }
        g.util[k] = (weight>0 ? fit/weight : 0.0)*(0.5+0.5*sgClamp(g.need[k],0.0,1.0))+0.25*sgRandom(g);
        if (g.util[k]>best) { best = g.util[k]; choice = k; }
    }
    // Doing nothing is always an option and wins when the Ghost leans towards stability.
    g.idleUtility = 0.10+0.30*g.intent[Stabilisation]+0.1*sgRandom(g);
    const bool room = activeCount(g)<g.maxActive && g.time-g.lastStart>=g.gap;
    if (!room || choice<0 || best<=g.idleUtility) { post(g,BusIdle,-1); return -1; }
    g.lastChoice = choice; g.lastUtility = best;
    g.severity[choice] = 0.05;
    g.started[choice] = g.time;
    g.seen[choice] = 0.0;
    g.investigated[choice] = 0.0;
    g.lastStart = g.time;
    g.starts += 1;
    post(g,BusStart,choice);
    return choice;
}

// Player feedback.
inline void investigate(Singularity& g, int k)
{
    if (g.severity[k]<=0 || g.investigated[k]>0) return;
    g.investigated[k] = g.time;
    g.investigatedCount += 1;
    post(g,BusInvestigated,k);
}
inline bool resolve(Singularity& g, int k)
{
    if (g.severity[k]<=0) return false;
    g.severity[k] = 0.0;
    g.ended[k] = g.time;
    g.resolvedCount += 1;
    g.responseSum += g.time-g.started[k];
    post(g,BusResolved,k);
    return true;
}

inline void coreTick(Singularity& g, double h)
{
    g.time += h;
    for (int k=0;k<g.kinds;++k)
    {
        if (g.severity[k]<=0) continue;
        const double age = g.time-g.started[k];
        if (g.duration[k]>0 && age>=g.duration[k])
        {
            g.severity[k] = sgToward(g.severity[k],0.0,h/60.0);
            if (g.severity[k]<=0) { g.severity[k] = 0.0; g.ended[k] = g.time; g.fadedCount += 1; post(g,BusFaded,k); }
        }
        else g.severity[k] = sgClamp(g.severity[k]+g.growth[k]*h,0.0,1.0);
    }
    g.sampleClock += h;
    if (g.sampleClock>=1.0) { g.sampleClock -= 1.0; resonate(g); }
    if (g.time>=g.nextDecision) { g.nextDecision = g.time+DecisionEvery; ghostDecide(g); }
}
// END SINGULARITY
}
