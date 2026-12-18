#include "../Source/Tralowiec207/HarborSim.h"
#include <iostream>
#include <iomanip>
#include <random>
#include <cstdlib>

using namespace Harbor;
int checks = 0;
void verify(bool ok, const char* message)
{
    if (!ok) { std::cerr << "FAIL " << message << "\n"; std::exit(1); }
    ++checks;
    std::cout << "ok  " << message << "\n";
}
void run(State& s, int steps) { while (steps-- > 0) tick(s); }
State basin()
{
    State s;
    s.x = 0; s.y = -31; s.u = 0; s.yaw = 0;
    return s;
}
int main()
{
    State s=basin();
    run(s, 1200);
    verify(s.u==0 && s.y==-31 && s.r==0, "Rest in calm water");
    s.helm=1;
    run(s,1200);
    verify(s.r==0 && s.yaw==0,"No steering at rest without flow");
    s=basin();
    order(s,8,8);
    tick(s);
    verify(s.portCmd==1 && s.port>0 && s.port<0.01,"Bounded demand and shaft lag");
    run(s,600);
    verify(s.u>1 && s.yaw==0 && s.v==0,"Equal screws give straight motion");
    const double speed=s.u;
    neutral(s);
    tick(s);
    verify(s.u>speed*.99 && s.port>0,"No instantaneous stop");
    s=basin(); s.u=1.5;
    run(s,1200);
    verify(s.u>0 && s.u<1.5 && s.x>8,"Coasting dissipates energy");
    s=basin(); order(s,5,0);
    State mirror=basin(); order(mirror,0,5);
    run(s,840);run(mirror,840);
    verify(s.yaw>0 && std::abs(s.yaw+mirror.yaw)<1e-8,"Differential yaw is mirrored");
    s=basin(); s.helm=-1; order(s,2,2);
    run(s,420);
    verify(s.r<0 && s.rudder<0,"Forward propeller wash turns rudders");
    s=basin(); s.currentY=.1; s.wind=.1; run(s,1200);
    verify(std::abs(s.y+30)<1e-8 && s.v==0,"Uniform current advects at rest");
    s=basin(); s.wind=6;run(s,600);
    verify(s.v>0 && s.y>-31,"Beam wind pushes broadside");
    s=State{}; sendLines(s);
    verify(s.phase==Sailing,"Cannot moor outside box");
    s=basin(); s.y=-4.5; s.r=.02;
    verify(gate(s)==4,"Fairlead rotation prevents premature capture");
    s.r=0; order(s,1,1);
    verify(gate(s)==5,"Neutral required before lines");
    neutral(s); sendLines(s); const double startY=s.y;
    verify(s.phase==Securing && s.y==startY,"No snap when attaching");
    run(s,7200);
    verify(s.phase==Berth && s.y>startY && s.y<-3.45,"Springs pull, fenders hold, crew finishes");
    s=basin(); s.y=-3.68; s.v=.47;run(s,60);
    verify(s.phase==Impact,"Hard contact fails");
    const double frozen=s.time;run(s,60);
    verify(s.time==frozen,"Terminal states freeze");
    s=basin(); s.y=-3.68; s.v=.10;run(s,600);
    verify(s.phase==Sailing && s.v<.02 && s.worst>0,"Soft contact absorbed");
    s=basin(); s.time=Limit-.001; tick(s);verify(s.phase==Timeout,"Time limit");
    s=basin(); s.x=83.01;tick(s);verify(s.phase==Outside,"Area boundary");
    s=basin(); s.y=-4.5;sendLines(s);s.hauling=LinesFast;s.v=-2;run(s,120);
    verify(s.phase==Parted,"Excess rope tension");
    s=State{};
    for(int i=0;i<21601 && s.phase<Berth;++i){ demoInput(s); tick(s); }
    verify(s.phase==Berth && s.score>70 && s.time<55,"Full tutorial from menu start to berth");
    std::cout<<std::setprecision(16)<<"DEMO "<<s.time<<" "<<s.x<<" "<<s.y<<" "<<s.yaw<<" "<<s.score<<"\n";
    std::mt19937 rng(207);
    for(int j=0;j<64;j++)
    {
        s=State{}; s.wind=j%11-5; s.currentX=(j%7-3)*.035;
        for(int i=0;i<21610 && s.phase<Berth;++i)
        {
            if (i%300==0) {order(s,int(rng()%5)-2,int(rng()%5)-2); s.helm=int(rng()%3)-1;}
            tick(s);
            if(!std::isfinite(s.x+s.y+s.u+s.v+s.r) || std::abs(s.u)>12 || s.y>0) return 2;
        }
    }
    verify(true,"64 randomized helm and engine sequences");
    std::cout << checks << " tests passed\n";
}
