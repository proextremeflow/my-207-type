#pragma once
// Campaign layer of Trałowiec: Świnoujście 1.0, shared by Unreal and the browser.
// Tools/build_preview.py converts the GAME section to JavaScript with the WORLD rules.
//
// It sits on top of the unchanged ship model: missions, map boundaries and shoals with
// checkpoints, the training-object placement exercise, the MAYDAY rescue, the smoke exercise
// and scoring. All rules are fictional game rules. Nothing here reproduces real equipment,
// signatures, procedures, patterns, spacing, depths or operational parameters.
//
// Saving a checkpoint and restoring it is done by the platform (a copy of State, World and Play),
// because only the platform can copy whole structs in both languages. This layer only says when.
#include "WorldSim.h"

namespace Harbor
{
// BEGIN GAME
constexpr int Missions = 10;
constexpr int Postcard = 11;
constexpr int NightReturn = 12;
// Artistic route in game metres. The same four gates drive guidance, radio and completion.
constexpr double HomeX[] = {390,-530,-1510,-2250};
constexpr double HomeY[] = {-250,78,5,-498};
constexpr int HomeGates = 4;
inline int homeGate(const State& s) { return s.step<HomeGates ? s.step : HomeGates-1; }
inline double homeDistance(const State& s)
{
    const int i=homeGate(s);
    return norm2d(HomeX[i]-s.x,HomeY[i]-s.y);
}
inline double homeCourse(const State& s)
{
    const int i=homeGate(s);
    const double angle=std::atan2(HomeY[i]-s.y,HomeX[i]-s.x)/Rad;
    return angle<0 ? angle+360.0 : angle;
}
// Text cue index. PL and EN are original game dialogue, never live radio.
inline int portCue(const State& s, const World& w)
{
    if (s.phase==Complete) return 5;
    if (s.time<14) return 0;
    if (s.time<28 || visibility(s)<1200 || s.sea>=6) return 1;
    for (int i=0;i<MaxCivil;++i)
        if (w.cgive[i]>0 || norm2d(w.cx[i]-s.x,w.cy[i]-s.y)<240) return 2;
    if (s.coastalMode==2 && s.step>1) return 4;
    if (s.x<400 && s.x>-2600 && std::abs(s.y)<800) return 3;
    return 6;
}
constexpr int Drops = 6;
constexpr int Puffs = 128;
constexpr int ScreenSamples = 20;
// Campaign mission -> model mission, start preset, sweep type.
constexpr double CampaignModel[] = {0,1,3,3,3,5,7,8,9,2,6};
constexpr double CampaignGear[] = {0,0,0,1,2,0,0,0,0,0,0};
// Synthetic placement sector at sea, away from the fairway and the port entrance.
constexpr double SectorX = 6200;
constexpr double SectorY = 3600;
constexpr double SectorRadius = 650;
// Smoke exercise: a line between two buoys in the bay, and the start of the ship.
constexpr double ScreenAX = 2300;
constexpr double ScreenAY = 2600;
constexpr double ScreenBX = 2300;
constexpr double ScreenBY = 3400;
// MAYDAY: helicopter base on the shore (game point) and the hoist time needed.
constexpr double HeliBaseX = -1800;
constexpr double HeliBaseY = -2600;
constexpr double HoistNeeded = 45;

struct Play
{
    double campaign = 0;
    double seed = 1;
    // Boundaries, shoals, checkpoints.
    double zone = 0;
    double zoneLeft = 10;
    double shoal = 0;
    double shoalLeft = 10;
    double restore = 0;
    double restores = 0;
    double checkpointDue = 0;
    double safeAge = 0;
    double safeX = 0;
    double safeY = 0;
    double safeYaw = 0;
    double scan = 0;
    double depth = 20;
    // Placement exercise.
    double placed = 0;
    double dropAnim = 0;
    double dropX[Drops] = {};
    double dropY[Drops] = {};
    double objX[Drops] = {};
    double objY[Drops] = {};
    double objErr[Drops] = {};
    // MAYDAY.
    double stage = 0;
    double stageTime = 0;
    double choice = 0;
    double wrongCalls = 0;
    double heliX = 0;
    double heliY = 0;
    double heliZ = 0;
    double heliYaw = 0;
    double zoneX = 0;
    double zoneY = 0;
    double stability = 0;
    double hoist = 0;
    double radioLine = 0;
    // Smoke.
    double smokeOn = 0;
    double emit = 0;
    double next = 0;
    double coverage = 0;
    double held = 0;
    double px[Puffs] = {};
    double py[Puffs] = {};
    double pz[Puffs] = {};
    double pr[Puffs] = {};
    double pa[Puffs] = {};
    // Result.
    double score = 0;
    double stars = 0;
};

inline double playRandom(Play& p)
{
    p.seed = lcg(p.seed);
    return p.seed/2147483647.0;
}

// Campaign mission 1-10. The seed reproduces procedural layouts after loading a save.
inline void startCampaign(Play& p, State& s, int mission, double level, int count, double seed)
{
    p.campaign = mission;
    p.seed = seed<1 ? 7.0*mission+1.0 : seed;
    p.restores = 0;
    if (mission==Postcard || mission==NightReturn)
    {
        const bool night=mission==NightReturn;
        embark(s,night ? 7 : 5);
        s.coastalMode=night ? 2 : 1;
        s.mission=0; s.targets=0; s.step=0;
        s.sea=night ? 2.0 : clampTo(level,0.0,10.0);
        s.seaGoal=s.sea; s.maxSea=s.sea;
        if (!night) { s.u=0; s.portCmd=0; s.stbdCmd=0; s.port=0; s.stbd=0; }
        setClock(s,night ? 1380.0 : 930.0);
        s.clockRun=night ? 1 : 0;
        p.safeX=s.x; p.safeY=s.y; p.safeYaw=s.yaw; p.checkpointDue=1;
        return;
    }
    if (mission<1 || mission>Missions) return;
    const int model = static_cast<int>(CampaignModel[mission]);
    startMission(s,model<=6 ? model : 6,model<=6 ? 1 : 4,level,count);
    s.gearType = static_cast<int>(CampaignGear[mission]);
    if (s.gearType>0) { s.areaSeed = s.areaSeed + 100.0*s.gearType; s.power = 2.0; s.charge = 0.0; }
    if (seed>=1 && model==6) s.areaSeed = seed;
    if (model>=7)
    {
        s.mission = model;
        s.targets = 0;
        s.sea = model==9 ? 4.0 : 3.0; s.seaGoal = s.sea; s.maxSea = s.sea;
        s.windFrom = -90*Rad; s.windGoal = s.windFrom;
        s.u = 2.4; s.portCmd = 0.4; s.stbdCmd = 0.4; s.port = 0.4; s.stbd = 0.4;
    }
    if (model==7) { s.x = 5500; s.y = 3000; s.yaw = 40*Rad; }
    if (model==8) { s.x = 3950; s.y = -2700; s.yaw = 0; s.targets = 3; s.areaSeed = 8001; }
    if (model==9) { s.x = 1700; s.y = 2200; s.yaw = 90*Rad; }
    // Placement points: seeded inside the synthetic sector, at least 180 m apart.
    for (int i=0;i<Drops;++i)
    {
        double x=0, y=0;
        for (int tries=0;tries<200;++tries)
        {
            const double a = 2*Pi*playRandom(p);
            const double r = (SectorRadius-80)*std::sqrt(playRandom(p));
            x = SectorX + r*std::cos(a); y = SectorY + r*std::sin(a);
            bool apart = true;
            for (int j=0;j<i;++j) if (norm2d(p.dropX[j]-x,p.dropY[j]-y)<180) apart = false;
            if (apart) break;
        }
        p.dropX[i] = x; p.dropY[i] = y;
    }
    p.placed = 0; p.dropAnim = 0;
    p.stage = 0; p.stageTime = 0; p.choice = 0; p.wrongCalls = 0; p.hoist = 0; p.stability = 0; p.radioLine = 0;
    p.heliX = HeliBaseX; p.heliY = HeliBaseY; p.heliZ = 0;
    p.smokeOn = 0; p.coverage = 0; p.held = 0; p.next = 0;
    for (int i=0;i<Puffs;++i) p.pa[i] = -1;
    p.zone = 0; p.shoal = 0; p.restore = 0; p.zoneLeft = 10; p.shoalLeft = 10;
    p.safeX = s.x; p.safeY = s.y; p.safeYaw = s.yaw; p.safeAge = 0; p.checkpointDue = 1;
    p.score = 0; p.stars = 0;
}

// Map edge: warning zone 800 m inside the playable area, hard limit at the area itself.
inline double edgeDistance(const State& s, const Coast& m)
{
    const double a = s.x-m.south, b = m.north-s.x, c = s.y-m.west, d = m.east-s.y;
    const double ab = a<b ? a : b, cd = c<d ? c : d;
    return ab<cd ? ab : cd;
}

// Boundaries and shoals. Restores are requested, never forced on the profile or the campaign.
inline void boundaryTick(Play& p, State& s, const Coast& m, double h)
{
    p.restore = 0;
    p.scan += h;
    if (p.scan >= 0.25) { p.scan = 0; p.depth = echo(s,m); }
    const double edge = edgeDistance(s,m);
    const double inZone = p.zone>0 ? (edge<820 ? 1.0 : 0.0) : (edge<800 ? 1.0 : 0.0);
    if (inZone>0 && p.zone==0) p.zoneLeft = 10;
    p.zone = inZone;
    if (p.zone>0) { p.zoneLeft -= h; if (p.zoneLeft<=0) p.restore = 1; }
    // Shoal: the sounder shows less than 4.5 m. The ship is slowed and has 10 s to get out.
    const double inShoal = p.depth<4.5 ? 1.0 : 0.0;
    if (inShoal>0 && p.shoal==0) p.shoalLeft = 10;
    p.shoal = inShoal;
    if (p.shoal>0)
    {
        // The clock stops while the engines are ordered astern or the ship is backing off.
        if (s.u > -0.3 && s.portCmd+s.stbdCmd >= 0) p.shoalLeft -= h;
        // Ahead is braked hard, astern is free: backing off is the way out.
        if (s.u>0) s.u *= 1.0-0.6*h;
        s.v *= 1.0-0.3*h; s.r *= 1.0-0.3*h;
        if (p.shoalLeft<=0) p.restore = 1;
    }
    // Touching the shore or the hard limit: back to the last safe pose at rest, then the shoal timer runs.
    if (s.phase==Aground || s.phase==Outside)
    {
        const bool outside = s.phase==Outside;
        s.phase = Sailing;
        s.x = p.safeX; s.y = p.safeY; s.yaw = p.safeYaw;
        s.u = 0; s.v = 0; s.r = 0;
        s.portCmd = 0; s.stbdCmd = 0; s.port = 0; s.stbd = 0;
        if (outside) p.restore = 1;
        else if (p.shoal==0) { p.shoal = 1; p.shoalLeft = 10; }
    }
    // Safe pose every second, checkpoint every 20 s while clear of edges and shoals.
    if (p.zone==0 && p.shoal==0 && s.phase==Sailing)
    {
        p.safeAge += h;
        if (std::floor(p.safeAge)!=std::floor(p.safeAge-h)) { p.safeX = s.x; p.safeY = s.y; p.safeYaw = s.yaw; }
        if (p.safeAge>=20) { p.checkpointDue = 1; p.safeAge = 0; }
    }
    if (p.restore>0) { p.restores += 1; p.zoneLeft = 10; p.shoalLeft = 10; p.zone = 0; p.shoal = 0; }
}

// Placement exercise (campaign 6): drop six inert training objects at six marked points.
inline int nearestDrop(const Play& p, const State& s)
{
    int best = -1;
    double d = 1e9;
    for (int i=0;i<Drops;++i)
    {
        double used = 0;
        for (int j=0;j<p.placed;++j) if (norm2d(p.objX[j]-p.dropX[i],p.objY[j]-p.dropY[i])<60) used = 1;
        const double r = norm2d(pointX(s,-19,0)-p.dropX[i],pointY(s,-19,0)-p.dropY[i]);
        if (used==0 && r<d) { d = r; best = i; }
    }
    return best;
}
inline bool dropObject(Play& p, const State& s)
{
    if (s.mission!=7 || s.phase!=Sailing || p.placed>=Drops || p.dropAnim>0) return false;
    if (std::abs(s.u)>3.0) return false;
    p.dropAnim = 4;
    return true;
}
inline void placementTick(Play& p, State& s, double h)
{
    if (p.dropAnim<=0) return;
    p.dropAnim -= h;
    if (p.dropAnim>0) return;
    const int k = static_cast<int>(p.placed);
    p.objX[k] = pointX(s,-19,0); p.objY[k] = pointY(s,-19,0);
    const int target = nearestDrop(p,s);
    p.objErr[k] = target>=0 ? norm2d(p.objX[k]-p.dropX[target],p.objY[k]-p.dropY[target]) : 999;
    p.placed += 1;
    if (p.placed>=Drops) s.phase = Complete;
}

// MAYDAY (campaign 7). Stages: 0 exercise, 1 injury reported, 2 call made, 3 helicopter inbound,
// 4 in the interaction zone with hoist, 5 hoist done and final report, then Complete.
inline bool radioCall(Play& p, const State& s, int option)
{
    if (s.mission!=8 || p.stage!=1) return false;
    p.choice = option;
    if (option!=1) { p.wrongCalls += 1; return false; }
    p.stage = 2; p.stageTime = 0;
    return true;
}
inline double stabilityIndex(const State& s, const Play& p)
{
    const double speed = std::abs(s.u);
    const double wind = std::abs(wrapPi(s.windFrom - s.yaw));
    const double rollRate = std::abs(s.roll)/(10*Rad);
    double k = 100 - 45*clampTo(rollRate,0.0,1.0) - 900*std::abs(s.r);
    k -= speed<1.5 ? 30*(1.5-speed) : speed>4.5 ? 15*(speed-4.5) : 0.0;
    k -= wind>35*Rad ? 25*clampTo((wind-35*Rad)/(60*Rad),0.0,1.0) : 0.0;
    k -= norm2d(s.x-p.zoneX,s.y-p.zoneY)>150 ? 40 : 0;
    return clampTo(k,0.0,100.0);
}
inline void maydayTick(Play& p, State& s, double h)
{
    p.stageTime += h;
    if (p.stage==0 && (s.time>90 || foundCount(s)>0)) { p.stage = 1; p.stageTime = 0; }
    if (p.stage==2 && p.stageTime>4)
    {
        p.stage = 3; p.stageTime = 0;
        // The zone lies 400 m ahead of the ship, toward the wind.
        p.zoneX = s.x + 400*std::cos(s.windFrom);
        p.zoneY = s.y + 400*std::sin(s.windFrom);
    }
    if (p.stage>=3 && p.stage<=5)
    {
        const double hx = p.stage==5 ? HeliBaseX : p.stage==4 ? pointX(s,-14,0) : p.zoneX;
        const double hy = p.stage==5 ? HeliBaseY : p.stage==4 ? pointY(s,-14,0) : p.zoneY;
        const double hz = p.stage==4 ? 20 : 70;
        const double dx = hx-p.heliX, dy = hy-p.heliY, d = norm2d(dx,dy);
        const double v = p.stage==4 ? bigger(6.0,1.5*d) : 50.0;
        const double step = d<v*h ? d : v*h;
        if (d>0.01) { p.heliX += dx/d*step; p.heliY += dy/d*step; p.heliYaw = std::atan2(dy,dx); }
        p.heliZ = approach(p.heliZ,hz,12*h);
    }
    if (p.stage==3 && norm2d(p.heliX-p.zoneX,p.heliY-p.zoneY)<30 && norm2d(s.x-p.zoneX,s.y-p.zoneY)<150)
    { p.stage = 4; p.stageTime = 0; }
    if (p.stage==4)
    {
        p.stability = stabilityIndex(s,p);
        p.hoist = p.stability>=60 ? p.hoist+h : bigger(0.0,p.hoist-0.3*h);
        if (p.hoist>=HoistNeeded) { p.stage = 5; p.stageTime = 0; p.radioLine = 1; }
    }
    if (p.stage==5 && p.stageTime>12) s.phase = Complete;
}

// Smoke exercise (campaign 8). A visual smoke generator at the stern; puffs drift with the wind,
// grow, thin and fade. The fictional goal: keep 60 % of a marked line covered for 20 s in total.
constexpr double SmokeLife = 110;
// Graphics quality changes only how many puffs are drawn, never the smoke simulation or the score.
inline void smokeTick(Play& p, State& s, double h)
{
    const double life = SmokeLife;
    if (p.smokeOn>0 && s.phase==Sailing)
    {
        p.emit += h*1.0;
        while (p.emit>=1)
        {
            p.emit -= 1;
            const int i = static_cast<int>(p.next);
            p.next = p.next+1>=Puffs ? 0 : p.next+1;
            p.px[i] = pointX(s,-20,0) + 2*(playRandom(p)-0.5);
            p.py[i] = pointY(s,-20,0) + 2*(playRandom(p)-0.5);
            p.pz[i] = 3; p.pr[i] = 3; p.pa[i] = 0;
        }
    }
    const double wx = windX(s), wy = windY(s);
    for (int i=0;i<Puffs;++i)
    {
        if (p.pa[i]<0) continue;
        p.pa[i] += h;
        if (p.pa[i]>life) { p.pa[i] = -1; continue; }
        const double swirl = std::sin(0.13*p.pa[i]+i);
        p.px[i] += (0.85*wx + 0.6*swirl)*h;
        p.py[i] += (0.85*wy + 0.6*std::cos(0.11*p.pa[i]+2*i))*h;
        p.pz[i] = bigger(2.0,p.pz[i]+(0.25-0.002*p.pa[i])*h);
        p.pr[i] = bigger(p.pr[i],3+1.1*p.pa[i]-0.004*p.pa[i]*p.pa[i]);
    }
    double covered = 0;
    for (int k=0;k<ScreenSamples;++k)
    {
        const double t = (k+0.5)/ScreenSamples;
        const double x = ScreenAX + (ScreenBX-ScreenAX)*t, y = ScreenAY + (ScreenBY-ScreenAY)*t;
        double dense = 0;
        for (int i=0;i<Puffs;++i)
        {
            if (p.pa[i]<0) continue;
            const double r = norm2d(p.px[i]-x,p.py[i]-y);
            if (r<p.pr[i]) dense += 1.0 - (p.pa[i]/life)*(p.pa[i]/life);
        }
        if (dense>=0.4) covered += 1;
    }
    p.coverage = covered/ScreenSamples;
    if (s.mission==9 && s.phase==Sailing)
    {
        p.held = p.coverage>=0.6 ? p.held+h : p.held;
        if (p.held>=20) s.phase = Complete;
    }
}
inline double puffDensity(const Play& p, int i)
{
    const double life = SmokeLife;
    return p.pa[i]<0 ? 0.0 : clampTo(1.0-(p.pa[i]/life)*(p.pa[i]/life),0.0,1.0);
}

// One step of the campaign layer, called after voyageTick at the model rate.
inline void playTick(Play& p, State& s, const Coast& m)
{
    if (!s.voyage) return;
    const double h = Dt;
    if (s.coastalMode==1)
    {
        // No countdown, penalties or mission failure. Return to the last safe position at rest.
        if (s.phase==Aground || s.phase==Outside)
        {
            s.phase=Sailing; s.x=p.safeX; s.y=p.safeY; s.yaw=p.safeYaw;
            s.u=0; s.v=0; s.r=0; s.port=0; s.stbd=0; neutral(s);
        }
        p.safeAge+=h;
        if (p.safeAge>=2 && echo(s,m)>5 && edgeDistance(s,m)>60)
        {
            p.safeX=s.x; p.safeY=s.y; p.safeYaw=s.yaw; p.safeAge=0;
        }
        return;
    }
    boundaryTick(p,s,m,h);
    if (s.coastalMode==2)
    {
        if (s.phase==Sailing && isNight(s) && homeDistance(s)<150)
        {
            s.step+=1;
            if (s.step==HomeGates) s.phase=Complete;
        }
        return;
    }
    if (s.mission==7) placementTick(p,s,h);
    if (s.mission==8) maydayTick(p,s,h);
    smokeTick(p,s,h);
}

// Score 0-3000 and 1-3 stars at the end of a mission. Graphics settings never change it.
inline double missionScore(Play& p, const State& s, double contacts)
{
    if (s.phase!=Complete) { p.score = 0; p.stars = 0; return 0; }
    double score = 1000;
    const double par = s.mission==1 ? 3000 : s.mission==2 ? 1100 : s.mission==5 ? 4200 : s.mission==7 ? 1500 : s.mission==8 ? 900 : s.mission==9 ? 600 : 1200;
    score += 800*clampTo((2*par-s.time)/par,0.0,1.0);
    if (s.targets>0) score += 600*clampTo(1.0*clearedCount(s)/bigger(1.0,s.trainingShots),0.0,1.0);
    if (s.mission==7)
    {
        double err = 0;
        for (int i=0;i<Drops;++i) err += p.objErr[i];
        score += 600*clampTo(1.0-err/(Drops*60.0),0.0,1.0);
    }
    if (s.mission==8) score += 600*clampTo(1.0-0.5*p.wrongCalls,0.0,1.0);
    if (s.mission==9) score += 600;
    score -= 150*s.faults + 120*p.restores + 200*contacts;
    p.score = std::floor(clampTo(score,0.0,3000.0));
    p.stars = p.score>=2200 ? 3 : p.score>=1500 ? 2 : 1;
    return p.score;
}
// END GAME
}
