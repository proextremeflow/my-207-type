#include "../Source/Tralowiec207/VoyageSave.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <iterator>

using namespace Harbor;
int main()
{
    std::ifstream input("Content/Data/Swina.nav",std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)),{});
    Coast m;
    assert(m.load(bytes.data(),int(bytes.size())));
    // Check round trips for each launch mode, corruption and index guards.
    for (int id=1; id<=NightReturn; ++id)
    {
        VoyageSave v;
        v.campaign=id;
        startCampaign(v.play,v.ship,id,2,4,0);
        initWorld(v.life,v.ship);
        for(int i=0;i<600;++i)
        {
            voyageTick(v.ship,m,0,false);
            worldTick(v.life,v.ship,m);
            playTick(v.play,v.ship,m);
        }
        std::uint8_t data[SaveBytes];
        encodeVoyage(v,data);
        VoyageSave copy;
        assert(decodeVoyage(copy,data,SaveBytes));
        assert(copy.ship.x==v.ship.x && copy.life.by[5]==v.life.by[5] && copy.play.dropX[3]==v.play.dropX[3]);
        assert(!decodeVoyage(copy,data,SaveBytes-1));
        data[19]^=1;
        assert(!decodeVoyage(copy,data,SaveBytes));
        v.life.bflock[4]=99;
        encodeVoyage(v,data);
        assert(!decodeVoyage(copy,data,SaveBytes));
    }
    State s;
    Play p;
    World w;
    startCampaign(p,s,Postcard,2,7,0);
    initWorld(w,s);
    assert(s.voyage==5 && s.mission==0 && !s.targets && !s.u && s.coastalMode==1);
    assert(wet(m,s.x,s.y) && !shoot(s));
    toggleGear(s);
    assert(s.gear==GearStowed);
    for(int i=0;i<4;i++){
        setSeason(s,i);
        assert(seasonOf(s)==i);
        assert(visibleGulls(s,0)<visibleGulls(s,3));
    }
    assert(beachCount(s,3)==0 && !shoreIce(s));
    setClock(s,120);
    for(int i=0;i<120*91;i++) weatherStep(s);
    assert(shoreIce(s));
    s.sea=7;
    assert(!shoreIce(s) && snowing(s));
    setSeason(s,1);
    assert(!shoreIce(s) && s.coldSeconds==0 && !snowing(s));
    s.sea=1;
    assert(!beachCount(s,3));
    setClock(s,820);
    const int summer=beachCount(s,3);
    const double noon=sunElevation(820,s.day);
    setSeason(s,2);
    assert(beachCount(s,3)>0 && beachCount(s,3)<summer && sunElevation(820,s.day)<noon);
    setSeason(s,0);
    assert(visibleGulls(s,3)==MaxBirds && gullInterval(s)<3);
    s.x=m.north-20;
    for(int i=0;i<120*14;i++) playTick(p,s,m);
    assert(!p.restores && !p.zone && !p.shoal && s.phase==Sailing);
    s.phase=Outside; playTick(p,s,m);
    assert(wet(m,s.x,s.y) && !s.u && !p.restores && s.phase==Sailing);
    s=State{};p=Play{};w=World{};
    startCampaign(p,s,NightReturn,0,0,0);
    initWorld(w,s);
    assert(isNight(s) && s.coastalMode==2 && !s.targets && portCue(s,w)==0);
    State day=s; Play q=p;
    day.x=HomeX[0];day.y=HomeY[0];setClock(day,820);
    playTick(q,day,m);assert(day.step==0);
    // Drive the real game coast, without teleportation or skipping the shoal checks.
    std::size_t next=0;
    for(int k=0;k<120*1600 && s.phase==Sailing;k++){
        if(k%30==0){
            auto seg=m.trail[next];
            if(norm2d(seg.toX-s.x,seg.toY-s.y)<145 && next+1<m.trail.size()) seg=m.trail[++next];
            const double err=wrapPi(std::atan2(seg.toY-s.y,seg.toX-s.x)-s.yaw)-8*s.r;
            s.helm=err>1.5*Rad ? 1 : err< -1.5*Rad ? -1 : 0;
        }
        voyageTick(s,m,0,false);
        worldTick(w,s,m);
        playTick(p,s,m);
        assert(!p.restore);
    }
    std::cout << "Night " << s.step << " gates, " << s.time << " s, " << p.restores << " restores\n";
    assert(s.step==HomeGates && s.phase==Complete && portCue(s,w)==5 && !p.restores);
    std::cout<<std::setprecision(17)<<"COASTAL "<<s.time<<" "<<s.x<<" "<<s.y<<" "<<homeCourse(s)<<" "<<homeDistance(s)<<" "<<s.step<<" "<<airTemperature(s)<<" "<<cloudOf(s)<<" "<<beachCount(s,3)<<"\n";
}
