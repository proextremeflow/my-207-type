#pragma once
// Walking through the ship in first person. Shared by Unreal and the browser (WALK section).
//
// The walkable space is a set of boxes in ship axes (x forward from midships, y to port, z up
// from the keel line used by the hull mesh): open decks, the corridor, the crew room, the
// technical room, the bridge, the engine room and the stairs between them. A box has a floor
// that is flat or rises linearly along x (stairs). A door is a box that joins two rooms and is
// walkable only while open. Walls are wherever no box is; the walker stops there or slides.
//
// The interior layout is an authored, fictional design for the game. It is not a plan of any
// real vessel. Proportions follow the existing deckhouse of the ship mesh (x -7.5 to 8.8); the
// bridge (floor 4.0) sits forward, the stairs to it rise inside the house just aft of it.
#include <cmath>

namespace Harbor
{
// BEGIN WALK
constexpr int Boxes = 17;
constexpr int Doors = 3;
// Rooms, for names, lighting and panels.
constexpr int RoomAftDeck = 0;
constexpr int RoomWalkway = 1;
constexpr int RoomForedeck = 2;
constexpr int RoomCorridor = 3;
constexpr int RoomCrew = 4;
constexpr int RoomTechnical = 5;
constexpr int RoomBridge = 6;
constexpr int RoomStairs = 7;
constexpr int RoomEngines = 8;
constexpr int RoomDoorway = 9;
constexpr double DeckFloor = 2.75;
constexpr double BridgeFloor = 4.0;
constexpr double EngineFloor = 0.6;
constexpr double EyeHeight = 1.6;
constexpr double WalkSpeed = 1.4;
//                               aft deck  walkways      foredeck, narrowing to the bow       corridor crew  tech   to bridge bridge engine stairs  engines doors: aft  crew  tech
constexpr double BoxX0[] =      {-19.0,    -8.0, -8.0,   8.8,  14.0,  15.0,  16.0,          -7.2,   -7.2,  -1.0,  1.6,     3.9,   -4.0,   -12.0,  -7.8, -4.6,  0.6};
constexpr double BoxX1[] =      { -7.5,     9.3,  9.3,  14.0,  15.0,  16.0,  17.0,           1.6,   -1.2,   3.0,  3.9,     7.0,   -0.9,    -4.0,  -7.0, -3.8,  1.4};
constexpr double BoxY0[] =      { -3.1,     2.5, -3.1,  -3.1, -2.65,  -2.2, -1.75,          -0.6,    0.9,  -2.2, -0.6,    -2.2,   -2.2,    -2.2,  -0.5,  0.5, -1.0};
constexpr double BoxY1[] =      {  3.1,     3.1, -2.5,   3.1,  2.65,   2.2,  1.75,           0.6,    2.2,  -0.9,  0.6,     2.2,   -0.9,     2.2,   0.5,  1.0, -0.5};
constexpr double BoxZ0[] =      { 2.75,    2.75, 2.75,  2.75,  2.75,  2.75,  2.75,          2.75,   2.75,  2.75, 2.75,     4.0,    0.6,     0.6,  2.75, 2.75, 2.75};
constexpr double BoxZ1[] =      { 2.75,    2.75, 2.75,  2.75,  2.75,  2.75,  2.75,          2.75,   2.75,  2.75,  4.0,     4.0,   2.75,     0.6,  2.75, 2.75, 2.75};
constexpr double BoxRoom[] =    {    0,       1,    1,     2,     2,     2,     2,             3,      4,     5,    7,       6,      7,      8,     9,    9,    9};
constexpr double BoxDoor[] =    {   -1,      -1,   -1,    -1,    -1,    -1,    -1,            -1,     -1,    -1,   -1,      -1,     -1,     -1,     0,    1,    2};
// Panels the player can use: engine room board, technical room rack, helm.
constexpr int PanelEngine = 1;
constexpr int PanelTech = 2;
constexpr int PanelHelm = 3;
constexpr double PanelX[] = {0, -9.0, 2.6, 6.6};
constexpr double PanelY[] = {0, 0.0, -1.8, 0.0};
constexpr double PanelZ[] = {0, 0.6, 2.75, 4.0};

struct Walk
{
    double x = -12.0;
    double y = 0.0;
    double z = 2.75;
    double yaw = 0.0;
    double pitch = -0.05;
    double box = 0.0;
    double open[Doors] = {};
    double goal[Doors] = {};
};

inline double boxFloor(int i, double x)
{
    const double t = (x-BoxX0[i])/(BoxX1[i]-BoxX0[i]);
    return BoxZ0[i]+(BoxZ1[i]-BoxZ0[i])*(t<0 ? 0.0 : (t>1 ? 1.0 : t));
}
inline bool insideBox(int i, double x, double y) { return x>=BoxX0[i] && x<=BoxX1[i] && y>=BoxY0[i] && y<=BoxY1[i]; }
inline bool passable(const Walk& w, int i) { return BoxDoor[i]<0 || w.open[static_cast<int>(BoxDoor[i])]>0.9; }

// The box that carries the walker at (x, y) from height z: the floor closest to z within a step.
inline int support(const Walk& w, double x, double y, double z)
{
    int best = -1;
    double gap = 0.5;
    for (int i=0;i<Boxes;++i)
    {
        if (!insideBox(i,x,y) || !passable(w,i)) continue;
        const double d = std::abs(boxFloor(i,x)-z);
        if (d<gap) { gap = d; best = i; }
    }
    return best;
}

inline bool tryMove(Walk& w, double x, double y)
{
    const int i = support(w,x,y,w.z);
    if (i<0) return false;
    w.x = x; w.y = y; w.z = boxFloor(i,x); w.box = i;
    return true;
}

// Move by (dx, dy). Blocked moves slide along walls; near a narrowing edge the walker is eased
// sideways (up to 0.6 m) into the box ahead, as along the bow.
inline void walkMove(Walk& w, double dx, double dy)
{
    if (dx==0 && dy==0) return;
    if (tryMove(w,w.x+dx,w.y+dy)) return;
    const double nx = w.x+dx;
    for (int i=0;i<Boxes;++i)
    {
        if (!passable(w,i) || nx<BoxX0[i] || nx>BoxX1[i] || std::abs(boxFloor(i,nx)-w.z)>=0.5) continue;
        const double y = w.y+dy<BoxY0[i] ? BoxY0[i] : (w.y+dy>BoxY1[i] ? BoxY1[i] : w.y+dy);
        if (std::abs(y-(w.y+dy))<=0.6 && tryMove(w,nx,y)) return;
    }
    if (dx!=0 && tryMove(w,w.x+dx,w.y)) return;
    if (dy!=0 && tryMove(w,w.x,w.y+dy)) return;
    // Up against a wall: close the remaining gap with shorter steps.
    for (int n=0;n<6;++n)
    {
        dx *= 0.5; dy *= 0.5;
        if (tryMove(w,w.x+dx,w.y+dy)) return;
    }
}

inline void initWalk(Walk& w, double x, double y, double z, double yaw)
{
    w.x = x; w.y = y; w.z = z; w.yaw = yaw; w.pitch = -0.05;
    for (int d=0;d<Doors;++d) { w.open[d] = 0; w.goal[d] = 0; }
    const int i = support(w,x,y,z);
    w.box = i<0 ? 0 : i;
    if (i>=0) w.z = boxFloor(i,x);
}

inline int roomOf(const Walk& w) { return static_cast<int>(BoxRoom[static_cast<int>(w.box)]); }

inline void walkStep(Walk& w, double forward, double strafe, double turn, double h)
{
    w.yaw += turn*1.6*h;
    while (w.yaw>3.141592653589793) w.yaw -= 2*3.141592653589793;
    while (w.yaw<-3.141592653589793) w.yaw += 2*3.141592653589793;
    const double c = std::cos(w.yaw), s = std::sin(w.yaw);
    const double step = WalkSpeed*h;
    // Short sub-steps, so a long frame never jumps through a thin wall or a closed door.
    const double dx = (forward*c+strafe*s)*step, dy = (-forward*s+strafe*c)*step;
    const int n = static_cast<int>(std::hypot(dx,dy)/0.05)+1;
    for (int i=0;i<n;++i) walkMove(w,dx/n,dy/n);
    for (int d=0;d<Doors;++d)
    {
        w.open[d] += (w.goal[d]>w.open[d] ? 1.0 : (w.goal[d]<w.open[d] ? -1.0 : 0.0))*1.5*h;
        w.open[d] = w.open[d]<0 ? 0.0 : (w.open[d]>1 ? 1.0 : w.open[d]);
    }
}

inline double doorX(int d) { const int i = Boxes-Doors+d; return 0.5*(BoxX0[i]+BoxX1[i]); }
inline double doorY(int d) { const int i = Boxes-Doors+d; return 0.5*(BoxY0[i]+BoxY1[i]); }
// The door within reach (1.6 m, same deck), or -1.
inline int doorNear(const Walk& w)
{
    int best = -1;
    double reach = 1.6;
    for (int d=0;d<Doors;++d)
    {
        const double r = std::hypot(doorX(d)-w.x,doorY(d)-w.y);
        if (r<reach && std::abs(BoxZ0[Boxes-Doors+d]-w.z)<0.5) { reach = r; best = d; }
    }
    return best;
}
// A door only closes when nobody stands in its frame.
inline bool toggleDoor(Walk& w, int d)
{
    if (d<0) return false;
    if (w.goal[d]>0 && insideBox(Boxes-Doors+d,w.x,w.y)) return false;
    w.goal[d] = w.goal[d]>0 ? 0.0 : 1.0;
    return true;
}
inline int panelNear(const Walk& w)
{
    for (int p=1;p<=3;++p)
        if (std::hypot(PanelX[p]-w.x,PanelY[p]-w.y)<1.4 && std::abs(PanelZ[p]-w.z)<0.5) return p;
    return 0;
}
// END WALK
}
