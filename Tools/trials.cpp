// Reproducible, synthetic trials for comparing parameter changes in the game.
// Run from project root, redirect stdout to a local CSV. No measured ship data.
#include "../Source/Tralowiec207/HarborSim.h"
#include <iostream>
#include <iomanip>
#include <string>

using namespace Harbor;

void trial(const std::string& name, double knots, double left, double right,
           double helm, double wind, double current, bool demo)
{
    State s;
    if (!demo)
    {
        s.x=0; s.y=-32; s.yaw=0;
        s.u=knots*Knot; s.portCmd=left; s.stbdCmd=right;
        s.helm=helm; s.wind=wind; s.currentX=current;
    }
    for (int i=0; i<=120*(demo?60:30); ++i)
    {
        if (demo) demoInput(s);
        if (i%30==0 || s.phase>=Berth)
        {
            std::cout << name << ',' << s.time << ',' << s.x << ',' << s.y << ','
                      << s.yaw/Rad << ',' << s.u << ',' << s.v << ',' << s.r/Rad << ','
                      << sog(s)/Knot << ',' << s.portCmd << ',' << s.stbdCmd << ','
                      << s.port << ',' << s.stbd << ',' << s.rudder/Rad << ','
                      << s.wind << ',' << s.currentX << ',' << bowGap(s) << ',' << sternGap(s)
                      << ',' << s.bowForce << ',' << s.sternForce << ',' << s.phase << '\n';
        }
        if (s.phase>=Berth) break;
        tick(s);
    }
}

int main()
{
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "scenario,time_s,x_m,y_m,yaw_deg,u_ms,v_ms,yaw_rate_deg_s,sog_kn,"
                 "left_cmd,right_cmd,left_shaft,right_shaft,rudder_deg,wind_y_ms,"
                 "current_x_ms,bow_gap_m,stern_gap_m,bow_N,stern_N,phase\n";
    trial("coast",2.5,0,0,0,0,0,false);
    trial("brake",2.5,-.6,-.6,0,0,0,false);
    trial("split",0,.4,-.4,0,0,0,false);
    trial("turn",2.5,.2,.2,1,0,0,false);
    trial("wind",0,0,0,0,4,.065,false);
    trial("demo",0,0,0,0,0,0,true);
}
