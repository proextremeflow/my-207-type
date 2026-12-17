// First-person walk through the fictional interior: doors, stairs, collisions, panels.
#include "../Source/Tralowiec207/ShipWalk.h"
#include <cassert>
#include <iostream>

using namespace Harbor;

static int checks = 0;
#define CHECK(cond) do { const bool ok_=(cond); if (!ok_) { std::cout << "FAIL line " << __LINE__ << " at " << w.x << " " << w.y << " " << w.z << std::endl; } assert(ok_); ++checks; } while (0)

// Walk straight towards a point (turning on the spot first) for at most `seconds`.
static double goTo(Walk& w, double x, double y, double seconds)
{
    w.yaw = std::atan2(-(y-w.y),x-w.x);
    double t = 0;
    while (t<seconds && std::hypot(x-w.x,y-w.y)>0.05) { walkStep(w,1,0,0,1.0/60); t += 1.0/60; }
    return std::hypot(x-w.x,y-w.y);
}
static void wait(Walk& w, double seconds) { for (double t=0;t<seconds;t+=1.0/60) walkStep(w,0,0,0,1.0/60); }

int main()
{
    Walk w; initWalk(w,-12,0,DeckFloor,0);
    CHECK(roomOf(w)==RoomAftDeck && w.z==DeckFloor);
    // 1. Closed aft door: the deckhouse stops the walker; sliding along the wall still works.
    CHECK(goTo(w,-6,0,10)>1.0 && w.x<-7.4 && w.x>-7.6);
    // 2. Open it, walk in, the corridor.
    const int d = doorNear(w);
    CHECK(d==0 && toggleDoor(w,d));
    wait(w,1);
    CHECK(w.open[0]==1);
    CHECK(goTo(w,-5,0,10)<0.06 && roomOf(w)==RoomCorridor);
    // 3. The door does not close on someone standing in it.
    goTo(w,-7.4,0,5);
    CHECK(roomOf(w)==RoomDoorway && !toggleDoor(w,0));
    goTo(w,-5,0,5);
    CHECK(toggleDoor(w,0)); wait(w,1); CHECK(w.open[0]==0);
    // 4. Crew room behind its own door.
    CHECK(goTo(w,-4.2,1.6,5)>0.5 && roomOf(w)==RoomCorridor);
    goTo(w,-4.2,0,5);
    CHECK(doorNear(w)==1 && toggleDoor(w,1)); wait(w,1);
    CHECK(goTo(w,-4.2,1.6,5)<0.06 && roomOf(w)==RoomCrew);
    goTo(w,-4.2,0,5);
    // 5. Stairs up to the bridge: the floor rises continuously, the helm is a panel there.
    goTo(w,1.2,0,20);
    double lastZ = w.z; bool smooth = true;
    w.yaw = 0;
    for (int i=0;i<200;++i) { walkStep(w,1,0,0,1.0/60); smooth = smooth && w.z>=lastZ && w.z-lastZ<0.05; lastZ = w.z; }
    CHECK(smooth);
    CHECK(goTo(w,6.6,0,10)<0.06 && roomOf(w)==RoomBridge && std::abs(w.z-BridgeFloor)<1e-12);
    CHECK(panelNear(w)==PanelHelm);
    // Bridge walls: forward is glass, not a way out.
    CHECK(goTo(w,12,0,5)>3 && w.x<=7.0);
    // 6. Down again, into the technical room through its door.
    goTo(w,3.0,0,10); goTo(w,1.0,0,10);
    CHECK(std::abs(w.z-DeckFloor)<1e-12 && roomOf(w)==RoomCorridor);
    CHECK(doorNear(w)==2 && toggleDoor(w,2)); wait(w,1);
    CHECK(goTo(w,1.0,-1.5,5)<0.06 && roomOf(w)==RoomTechnical);
    goTo(w,2.6,-1.5,5);
    CHECK(panelNear(w)==PanelTech);
    // 7. Engine room stairs from the technical room, down to the engine panel.
    goTo(w,-0.95,-1.5,10);
    CHECK(goTo(w,-4.5,-1.5,10)<0.06);
    CHECK(std::abs(w.z-EngineFloor)<1e-9 && roomOf(w)==RoomEngines);
    CHECK(goTo(w,-9,0,10)<0.06 && roomOf(w)==RoomEngines && panelNear(w)==PanelEngine);
    // And back up the same way.
    goTo(w,-4.5,-1.5,10); goTo(w,0.5,-1.5,10);
    CHECK(std::abs(w.z-DeckFloor)<1e-12 && roomOf(w)==RoomTechnical);
    // 8. The open deck: along the starboard walkway to the bow, eased in as it narrows.
    Walk o; initWalk(o,-12,-3,DeckFloor,0);
    for (int i=0;i<60*25;++i) walkStep(o,1,0,0,1.0/60);
    CHECK(o.x>16.9 && std::abs(o.y)<=1.75 && roomOf(o)==RoomForedeck);
    // The bulwark stops a walk over the side.
    Walk e; initWalk(e,-12,0,DeckFloor,-1.5707963267948966);
    for (int i=0;i<60*10;++i) walkStep(e,1,0,0,1.0/60);
    CHECK(e.y<=3.1 && e.y>3.0);
    // A long frame (0.5 s) does not jump through the closed aft door.
    Walk f; initWalk(f,-7.6,0,DeckFloor,0);
    walkStep(f,1,0,0,0.5);
    CHECK(f.x<-7.4 && roomOf(f)==RoomAftDeck);
    std::cout << "OK  " << checks << " walk checks: doors, stairs, walls, panels, rooms" << std::endl;
    std::cout.precision(17);
    std::cout << "WALK " << w.x << " " << w.y << " " << w.z << " " << o.x << " " << o.y << " " << e.y << std::endl;
    return 0;
}
