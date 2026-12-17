// Integrated bridge: telegraph levers, wheel, compass, GNSS and map, anemometer, autopilot,
// device power, night mode, alarms. Every reading must come from the one ship State.
#include "../Source/Tralowiec207/BridgeSim.h"
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

using namespace Harbor;

static Coast m;
static int checks = 0;
#define CHECK(x) do { const bool ok_=(x); if (!ok_) { std::cout << "FAIL line " << __LINE__ << std::endl; } assert(ok_); ++checks; } while (0)

static void step(Bridge& b, State& s) { voyageTick(s,m,0,false); bridgeTick(b,s,m); }
static State sea(double level)
{
    State s;
    embark(s,4);
    setWeather(s,level); s.sea=s.seaGoal; s.maxSea=s.sea;
    return s;
}

int main()
{
    std::ifstream input("Content/Data/Swina.nav",std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)),{});
    CHECK(m.load(bytes.data(),int(bytes.size())));

    // 1-2. Levers: eleven notches per engine, independent, animation follows the commanded state.
    {
        State s=sea(1); Bridge b; initBridge(b,s);
        for (int n=-5;n<=5;++n)
        {
            telegraph(s,0,n);
            CHECK(std::abs(s.portCmd-n/5.0)<1e-12 && notchOf(s.portCmd)==n);
        }
        telegraph(s,0,5); telegraph(s,1,-3);
        CHECK(s.portCmd==1.0 && std::abs(s.stbdCmd+0.6)<1e-12);
        telegraph(s,1,2);
        CHECK(s.portCmd==1.0);
        order(s,-1,0);
        CHECK(notchOf(s.portCmd)==4 && notchOf(s.stbdCmd)==2);
        for (int k=0;k<120;++k) step(b,s);
        CHECK(std::abs(b.leverPort-s.portCmd)<1e-9 && std::abs(b.leverStbd-s.stbdCmd)<1e-9);
        telegraph(s,0,-5);
        step(b,s);
        CHECK(b.leverPort>s.portCmd && b.leverPort<0.8);
        std::cout << "OK  telegraph: 11 notches per engine, independent, levers match the commands within 1 s\n";
    }

    // 3. Wheel follows the helm; the rudder indicator shows the model rudder.
    {
        State s=sea(1); Bridge b; initBridge(b,s);
        s.helm=1;
        for (int k=0;k<120*7;++k) step(b,s);
        CHECK(std::abs(b.wheel-WheelLock)<1e-9 && std::abs(rudderDeg(s)-32)<0.01);
        s.helm=-0.5;
        for (int k=0;k<120*10;++k) step(b,s);
        CHECK(std::abs(b.wheel+0.5*WheelLock)<1e-9 && std::abs(rudderDeg(s)+16)<0.01);
        std::cout << "OK  wheel " << b.wheel << " deg for helm -0.5, rudder " << rudderDeg(s) << " deg\n";
    }

    // 4. Compass 000-359 and the shortest turn across north.
    {
        CHECK(std::abs(headingDeg(-0.5*Rad)-359.5)<1e-9);
        CHECK(std::abs(headingDeg(360.2*Rad)-0.2)<1e-9);
        CHECK(std::abs(headingDeg(725*Rad)-5)<1e-9);
        CHECK(std::abs(turnTo(359*Rad,1*Rad)/Rad-2)<1e-9);
        CHECK(std::abs(turnTo(1*Rad,359*Rad)/Rad+2)<1e-9);
        State s=sea(1); s.yaw=-1*Rad;
        CHECK(std::abs(headingDeg(s.yaw)-heading(s))<1e-9);
        std::cout << "OK  gyrocompass wraps through 360 and turns the short way\n";
    }

    // 5. GNSS and chart: same frame as the map; SOG and COG agree with the track.
    {
        State s=sea(1); Bridge b; initBridge(b,s);
        CHECK(std::abs(gameX(latitude(s))-s.x)<1e-6 && std::abs(gameY(longitude(s))-s.y)<1e-6);
        s.portCmd=s.stbdCmd=0.6; s.helm=0.2;
        for (int k=0;k<120*60;++k) step(b,s);
        const double x0=s.x, y0=s.y, v=sog(s), c=cog(s);
        for (int k=0;k<120;++k) step(b,s);
        const double track=std::atan2(s.y-y0,s.x-x0), dist=norm2d(s.x-x0,s.y-y0);
        CHECK(std::abs(turnTo(c,track))<3*Rad && std::abs(dist-v)<0.2);
        std::cout << "OK  GNSS: SOG " << v << " m/s against " << dist << " m in 1 s, COG within " << std::abs(turnTo(c,track))/Rad << " deg of the track\n";
    }

    // 6. Wind: true wind from the weather model; apparent wind adds the ship's own motion.
    {
        State s=sea(5); s.windFrom=0; s.windGoal=0;
        s.yaw=0; s.u=4; s.v=0; s.r=0;
        CHECK(std::abs(headingDeg(trueWindFrom(s))-0)<1e-6);
        CHECK(std::abs(trueWindSpeed(s)-windSpeed(s)*gustFactor(s))<1e-9);
        CHECK(std::abs(apparentSpeed(s)-(trueWindSpeed(s)+4+0*s.currentX))<0.05+std::abs(s.currentX)+std::abs(s.currentY));
        CHECK(std::abs(apparentAngle(s))<3*Rad);
        s.yaw=Pi/2;
        const double beam=apparentAngle(s)/Rad;
        CHECK(beam< -50 && beam> -90);
        s.u=0;
        CHECK(std::abs(apparentAngle(s)/Rad+90)<3);
        std::cout << "OK  anemometer: head wind adds speed, beam wind seen " << beam << " deg off the bow when under way\n";
    }

    // 7. Night mode, brightness and device power with warm-up; GNSS alarm when off.
    {
        State s=sea(1); Bridge b; initBridge(b,s);
        for (int k=0;k<120*10;++k) step(b,s);
        CHECK(deviceOn(b,0) && !hasAlarm(b,AlarmGnss) && !hasAlarm(b,AlarmPower));
        switchDevice(b,0,false); step(b,s);
        CHECK(!deviceOn(b,0) && hasAlarm(b,AlarmGnss) && hasAlarm(b,AlarmPower) && b.acknowledged==0);
        switchDevice(b,0,true);
        for (int k=0;k<120*5;++k) step(b,s);
        CHECK(!deviceOn(b,0));
        for (int k=0;k<120*2;++k) step(b,s);
        CHECK(deviceOn(b,0) && !hasAlarm(b,AlarmGnss));
        b.night=1; b.brightness=0.2;
        step(b,s);
        CHECK(b.night==1 && b.brightness==0.2);
        std::cout << "OK  device power with warm-up, GNSS alarm, night mode\n";
    }

    // Autopilot: holds a course across north in 3 B, then drops out without the gyro.
    {
        State s=sea(3); Bridge b; initBridge(b,s);
        s.yaw=-20*Rad; s.portCmd=s.stbdCmd=0.6;
        setCourseTo(b,10*Rad); b.autopilot=1;
        double worst=0;
        for (int k=0;k<120*300;++k) { step(b,s); if (k>120*90) worst=std::max(worst,std::abs(turnTo(s.yaw,b.setCourse))); }
        CHECK(worst<3*Rad);
        stepCourse(b,-15);
        CHECK(std::abs(headingDeg(b.setCourse)-355)<1e-9);
        switchDevice(b,1,false); step(b,s);
        CHECK(b.autopilot==0);
        std::cout << "OK  autopilot holds 010 across north within " << worst/Rad << " deg in 3 B; off without the gyro\n";
    }

    // Fuel and temperatures follow the shafts; alarms for heel and shallow water.
    {
        State a=sea(1), c=sea(1); Bridge p, q; initBridge(p,a); initBridge(q,c);
        a.portCmd=a.stbdCmd=1; c.portCmd=c.stbdCmd=0.2;
        for (int k=0;k<120*600;++k) { step(p,a); step(q,c); }
        CHECK(p.fuel<q.fuel && p.tempPort>q.tempPort+15);
        State s; embark(s,1); Bridge b; initBridge(b,s);
        for (int k=0;k<120*10;++k) step(b,s);
        CHECK(std::abs(b.depth-echo(s,m))<0.2);  // sampled every 0.25 s
        std::cout << "OK  fuel " << p.fuel << " vs " << q.fuel << " after 10 min, engines " << p.tempPort << " vs " << q.tempPort << " C\n";
    }

    // 8-9. The bridge reads the ship and only acts through commands: same state as without it.
    {
        State a=sea(4), c=a; Bridge b; initBridge(b,c);
        for (int k=0;k<120*200;++k)
        {
            a.helm=c.helm=k<120*100 ? 0.4 : -0.3;
            a.portCmd=c.portCmd=0.6; a.stbdCmd=c.stbdCmd=0.4;
            voyageTick(a,m,0,false); voyageTick(c,m,0,false); bridgeTick(b,c,m);
        }
        CHECK(std::memcmp(&a,&c,sizeof(State))==0);
        std::cout << "OK  ship state bit-identical with the bridge running\n";
    }

    // Parity sample for C++ and JavaScript.
    {
        State s=sea(3); Bridge b; initBridge(b,s);
        s.yaw=-20*Rad; s.portCmd=0.8; s.stbdCmd=0.4; setCourseTo(b,30*Rad); b.autopilot=1; b.wipers=1;
        for (int k=0;k<120*120;++k) step(b,s);
        std::cout.precision(17);
        std::cout << "BRIDGE " << headingDeg(s.yaw) << " " << sog(s) << " " << headingDeg(cog(s)) << " " << latitude(s) << " " << longitude(s)
                  << " " << apparentAngle(s) << " " << b.fuel << " " << b.tempPort << " " << b.wheel << " " << b.leverStbd << " " << b.wiperAngle << " " << b.alarms << "\n";
    }
    std::cout << "OK  " << checks << " bridge checks\n";
}
