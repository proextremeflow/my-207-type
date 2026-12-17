#include "../Source/Tralowiec207/HarborSim.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <iostream>

using namespace Harbor;
int main()
{
    std::ifstream input("Content/Data/Swina.nav",std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)),{});
    Coast m;
    assert(!m.load(bytes.data(),int(bytes.size())-1));
    assert(m.load(bytes.data(),int(bytes.size())));
    assert(m.edges.size()>3000 && m.trail.size()>=25);
    for (int i=1;i<=7;++i)
    {
        State s;
        embark(s,i);
        contact(s,m);
        assert(s.phase==Sailing && echo(s,m)>0 && heading(s)>=0 && heading(s)<360);
        sendLines(s);
        for (int j=0;j<120*30;++j) voyageTick(s,m,0,false);
        assert(s.phase==Sailing);
    }
    assert(!wet(m,-1547,260) && wet(m,8000,0));
    int samples=0;
    for (auto line : m.trail)
    {
        State s;
        embark(s,1);
        double dx=line.toX-line.x,dy=line.toY-line.y;
        s.yaw=std::atan2(dy,dx);
        double length=norm2d(dx,dy);
        for (int j=0;j<length;++j)
        {
            s.x=line.x+dx*j/length; s.y=line.y+dy*j/length;
            contact(s,m);
            assert(s.phase==Sailing);
            samples++;
        }
    }
    std::cout << "OK  7 starts, " << samples << " hull samples along game trail\n";
    State s;
    embark(s,3);
    for(int i=0;i<120*900 && s.phase==Sailing;++i) voyageTick(s,m,0,false);
    std::cout<<"Canal run "<<s.phase<<"  "<<s.time<<"  "<<s.x<<"  "<<s.y<<"\n";
    assert(s.time>180 && s.phase==Outside && s.x<m.south+25);
    s=State{};
    embark(s,5);
    for(int i=0;i<120*180 && s.phase==Sailing;++i) voyageTick(s,m,0,false);
    assert(s.phase==Aground);
    assert(!shoot(s));
    s=State{};
    assert(!shoot(s));
    embark(s,4);
    assert(shoot(s) && hitCount(s)==1 && s.lastHit && !shoot(s));
    for (int i=0;i<85;++i) voyageTick(s,m,-1,false);
    assert(shoot(s) && hitCount(s)==2);
    for (int i=0;i<177;++i) voyageTick(s,m,1,false);
    assert(shoot(s) && hitCount(s)==3);
    for (int i=0;i<360;++i) voyageTick(s,m,1,true);
    assert(hitCount(s)==3 && !s.lastHit && s.shots>10 && s.aim<=65*Rad);
    std::cout << "OK  shore, chart boundary, target hit / miss, cooldown, traverse limit\n";
    s=State{};
    embark(s,2);
    for (int i=0;i<1200;++i)
    {
        s.helm=i<430 ? 1 : 0;
        voyageTick(s,m,-1,i<180);
    }
    std::cout.precision(17);
    std::cout << "VOYAGE " << s.x << " " << s.y << " " << s.yaw << " "
              << echo(s,m) << " " << s.shots << " " << s.splashY << "\n";
}
