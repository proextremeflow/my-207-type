// Systemic world 0.5: seabirds and civilian traffic. The ship is a fixture here: tests place it
// and give engine orders, then check how the world reacts. The world must never change the ship.
#include "../Source/Tralowiec207/WorldSim.h"
#include <cassert>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

using namespace Harbor;

static Coast m;
static int checks = 0;
#define CHECK(x) do { const bool ok_=(x); if (!ok_) { std::cout << "FAIL line " << __LINE__ << std::endl; } assert(ok_); ++checks; } while (0)

static void run(World& w, State& s, double seconds, bool shipMoves)
{
    const long n = long(seconds*120);
    for (long k=0;k<n;++k)
    {
        if (shipMoves) voyageTick(s,m,0,false);
        else { s.time += Dt; weatherStep(s); }
        worldTick(w,s,m);
    }
}
static int roosting(const World& w) { int n=0; for (int i=0;i<MaxBirds;++i) n += w.bmode[i]==2; return n; }
static int onWater(const World& w) { int n=0; for (int i=0;i<MaxBirds;++i) n += w.bmode[i]==1; return n; }
static int nearCount(const World& w, double x, double y, double r)
{
    int n=0;
    for (int i=0;i<MaxBirds;++i) n += norm2d(w.bx[i]-x,w.by[i]-y) < r;
    return n;
}
static bool sane(const World& w)
{
    for (int i=0;i<MaxBirds;++i)
        if (!std::isfinite(w.bx[i]) || !std::isfinite(w.by[i]) || !std::isfinite(w.bz[i]) || w.bz[i] > 60.5 || w.bz[i] < -20) return false;
    for (int k=0;k<MaxCivil;++k)
        if (!std::isfinite(w.cx[k]) || !wet(m,w.cx[k],w.cy[k])) return false;
    return true;
}
static State fixture(int preset, double sea, double clock)
{
    State s;
    embark(s,preset);
    setWeather(s,sea); s.sea=s.seaGoal; s.maxSea=s.sea;
    setClock(s,clock);
    return s;
}

int main()
{
    std::ifstream input("Content/Data/Swina.nav",std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(input)),{});
    CHECK(m.load(bytes.data(),int(bytes.size())));

    // 1. Every civilian route runs through water, sampled every 5 m.
    for (int k=0;k<MaxCivil;++k)
        for (int leg=0;leg+1<RouteCount[k];++leg)
        {
            const double ax=routeX(k,leg), ay=routeY(k,leg), bx=routeX(k,leg+1), by=routeY(k,leg+1);
            const int steps=int(norm2d(bx-ax,by-ay)/5)+1;
            for (int j=0;j<=steps;++j) CHECK(wet(m,ax+(bx-ax)*j/steps,ay+(by-ay)*j/steps));
        }
    std::cout << "OK  civilian routes in water\n";

    // 2. The world never changes the ship: a voyage with and without it is bit-identical.
    {
        State a=fixture(1,3,780), b=a;
        World w; initWorld(w,b);
        for (int k=0;k<120*300;++k)
        {
            a.helm = k<120*100 ? 0.3 : -0.2;
            b.helm = a.helm;
            voyageTick(a,m,0,k%600==0); voyageTick(b,m,0,k%600==0); worldTick(w,b,m);
        }
        CHECK(std::memcmp(&a,&b,sizeof(State))==0);
        std::cout << "OK  ship state bit-identical with the world running\n";
    }

    // 3. Calm afternoon: flocks stay together, birds within bounds, civilian traffic moves.
    {
        State s=fixture(4,2,900);
        s.u=0; s.portCmd=s.stbdCmd=s.port=s.stbd=0;
        World w; initWorld(w,s);
        double startX[MaxCivil];
        for (int k=0;k<MaxCivil;++k) startX[k]=norm2d(w.cx[k],w.cy[k]);
        run(w,s,600,false);
        CHECK(sane(w));
        int moved=0;
        for (int k=0;k<MaxCivil;++k) moved += std::abs(norm2d(w.cx[k],w.cy[k])-startX[k])>300;
        CHECK(moved>=4);
        double spread=0;
        for (int f=0;f<Flocks;++f)
        {
            double cx=0, cy=0, far=0;
            for (int i=f*16;i<f*16+16;++i) { cx+=w.bx[i]/16; cy+=w.by[i]/16; }
            for (int i=f*16;i<f*16+16;++i) far=bigger(far,norm2d(w.bx[i]-cx,w.by[i]-cy));
            spread=bigger(spread,far);
        }
        CHECK(spread<220);
        std::cout << "OK  calm day: " << moved << " of " << MaxCivil << " civilian vessels under way, largest flock radius " << spread << " m\n";
    }

    // 4. Gulls follow a slow working ship, then scatter when the gun fires.
    {
        State s=fixture(7,2,780);
        s.portCmd=s.stbdCmd=0.35;
        World w; initWorld(w,s);
        run(w,s,200,true);
        CHECK(s.phase==Sailing && std::abs(s.u)<4.5);
        const int behind=nearCount(w,pointX(s,-45,0),pointY(s,-45,0),200);
        CHECK(behind>=10);
        s.shotTime=s.time;
        const double before=nearCount(w,s.x,s.y,150);
        run(w,s,8,true);
        const double after=nearCount(w,s.x,s.y,150);
        CHECK(after<before);
        std::cout << "OK  " << behind << " gulls following astern, " << before << " near the ship before the shot, " << after << " after 8 s\n";
    }

    // 5. Calm water: a flock settles, and the ship flushes it when it passes within 120 m.
    {
        State s=fixture(4,1,780);
        s.u=0; s.portCmd=s.stbdCmd=s.port=s.stbd=0;
        World w; initWorld(w,s);
        double t=0;
        while (onWater(w)<10 && t<1200) { run(w,s,10,false); t+=10; }
        CHECK(onWater(w)>=10);
        int sitter=-1;
        for (int i=0;i<MaxBirds;++i) if (w.bmode[i]==1) { sitter=i; break; }
        s.x=w.bx[sitter]+60; s.y=w.by[sitter];
        run(w,s,1,false);
        CHECK(w.flushed>=1 && w.flushed<=16 && w.bmode[sitter]==0);
        std::cout << "OK  " << onWater(w) << " birds still on the water after a flush of " << w.flushed << " (settled after " << t << " s)\n";
    }

    // 6. Night: flocks go to their shore roosts. Dawn: they leave.
    {
        State s=fixture(4,2,1350);
        s.u=0; s.portCmd=s.stbdCmd=s.port=s.stbd=0;
        World w; initWorld(w,s);
        run(w,s,900,false);
        CHECK(roosting(w)>=40);
        setClock(s,600);
        run(w,s,30,false);
        CHECK(roosting(w)==0);
        std::cout << "OK  night roost and morning departure\n";
    }

    // 7. Gale: yachts and the tour boat return and wait in port; the passenger ferry keeps going.
    {
        State s=fixture(4,7,780);
        s.u=0; s.portCmd=s.stbdCmd=s.port=s.stbd=0;
        World w; initWorld(w,s);
        run(w,s,6000,false);
        for (int k : {2,4,5})
        {
            CHECK(norm2d(w.cx[k]-routeX(k,0),w.cy[k]-routeY(k,0))<40);
            CHECK(w.cu[k]<0.3);
        }
        CHECK(roosting(w)==0);
        std::cout << "OK  gale 7: leisure craft back at their first point, ferry " << w.cu[0] << " m/s\n";
    }

    // 8. Fog: slower traffic and fog signals.
    {
        State s=fixture(4,2,780);
        s.u=0; s.portCmd=s.stbdCmd=s.port=s.stbd=0;
        setFog(s,0.9);
        World w; initWorld(w,s);
        run(w,s,300,false);
        CHECK(w.horns>=1);
        CHECK(w.cu[0] < 0.6*CivilSpeed[0]+0.05);
        std::cout << "OK  fog: " << w.horns << " sound signals, ferry " << w.cu[0] << " m/s\n";
    }

    // 9. City ferries: both cross, stop for the dwell time, never turn round, never touch each other,
    //    and stop short of a ship parked on the crossing. A busy fairway delays the departure.
    {
        State s=fixture(4,1,780);
        s.u=0; s.portCmd=s.stbdCmd=s.port=s.stbd=0;
        World w; initWorld(w,s);
        int visits[2]={0,0};
        double least=1e9, before[2]={w.cwait[1],w.cwait[8]};
        for (int j=0;j<2400;++j)
        {
            run(w,s,1,false);
            for (int q=0;q<2;++q)
            {
                const int k=q ? 8 : 1;
                if (w.cwait[k]>before[q]+50) ++visits[q];
                before[q]=w.cwait[k];
                CHECK(w.cyaw[k]>96*Rad && w.cyaw[k]<107.1*Rad);
            }
            least=std::fmin(least,norm2d(w.cx[1]-w.cx[8],w.cy[1]-w.cy[8]));
        }
        CHECK(visits[0]>=6 && visits[1]>=6);
        CHECK(least>22);
        std::cout << "OK  city ferries: " << visits[0] << " and " << visits[1] << " landings in 40 min, closest " << least << " m\n";
        initWorld(w,s);
        s.x=-2640; s.y=-1230; s.yaw=0;
        for (int j=0;j<300;++j) run(w,s,1,false);
        CHECK(w.warnings>=1);
        CHECK(w.contacts==0);
        CHECK(norm2d(w.cx[1]-s.x,w.cy[1]-s.y)<170 && w.cu[1]<0.01);
        World v; initWorld(v,s); s.u=2; v.cwait[1]=1;
        for (int j=0;j<30;++j) { for (int i=0;i<120;++i) worldTick(v,s,m); }
        CHECK(v.cwait[1]>0 && v.cx[1]==routeX(1,0));
        std::cout << "OK  city ferry stops before the ship and waits for a busy fairway\n";
    }

    // 9b. Large ships cover the whole fairway both ways, on their own side, without touching each other.
    {
        State s=fixture(4,1,780);
        s.u=0; s.portCmd=s.stbdCmd=s.port=s.stbd=0;
        World w; initWorld(w,s);
        double south=1e9, north=-1e9, least=1e9;
        for (int j=0;j<3*3600;++j)
        {
            run(w,s,1,false); s.clock=780;
            CHECK(sane(w));
            south=std::fmin(south,w.cx[6]); north=std::fmax(north,w.cx[6]);
            for (int a : {0,6,7}) for (int b : {0,6,7}) if (a<b) least=std::fmin(least,norm2d(w.cx[a]-w.cx[b],w.cy[a]-w.cy[b]));
        }
        std::cout << "    container ship from " << north << " to " << south << ", closest pass of large ships " << least << " m\n";
        CHECK(south<-7300 && north>8800);
        CHECK(least>45);
        std::cout << "OK  large ships reach both ends of the fairway\n";
    }

    // 10. Determinism and the C++/JS parity sample.
    {
        State a=fixture(1,4,1200), b=a;
        World u, v; initWorld(u,a); initWorld(v,b);
        double hx=0, hy=0, hz=0, cx=0, cy=0;
        for (int k=0;k<120*120;++k)
        {
            a.helm=b.helm=k<120*60 ? 0.4 : -0.4;
            if (k==120*10) { a.shotTime=a.time; b.shotTime=b.time; }
            voyageTick(a,m,0,false); worldTick(u,a,m);
            voyageTick(b,m,0,false); worldTick(v,b,m);
            // Birds are sampled at 25 s: flocking is chaotic and libm and V8 trigonometry differ in
            // the last bit, which grows over minutes. Traffic and counters are compared at 120 s.
            if (k==120*25) for (int i=0;i<MaxBirds;++i) { hx+=u.bx[i]; hy+=u.by[i]; hz+=u.bz[i]; }
        }
        CHECK(std::memcmp(&u,&v,sizeof(World))==0);
        for (int k=0;k<MaxCivil;++k) { cx+=u.cx[k]; cy+=u.cy[k]; }
        std::cout.precision(17);
        std::cout << "WORLD " << hx << " " << hy << " " << hz << " " << cx << " " << cy << " " << u.flushed << " " << u.warnings << " " << u.horns << "\n";
    }

    // 11. Cost of one world update (48 birds, 10 vessels).
    {
        State s=fixture(1,3,780);
        World w; initWorld(w,s);
        const auto t0=std::chrono::steady_clock::now();
        for (int k=0;k<120*600;++k) { s.time+=Dt; worldTick(w,s,m); }
        const double us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t0).count()/(120*600/4);
        std::cout << "OK  world update " << us << " us (every 4th model step)\n";
    }
    std::cout << "OK  " << checks << " world checks\n";
}
