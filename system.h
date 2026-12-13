#pragma once
#include "flight.h"
#include <string>

namespace sol {
// Keep in itinerary order; indices are also material IDs in system.frag.
enum Body { Sun, Mercury, Venus, Earth, Moon, Mars, Phobos, Deimos, Ceres,
    Jupiter, Io, Europa, Ganymede, Callisto, Saturn, Enceladus, Rhea, Titan,
    Uranus, Miranda, Neptune, Triton, Charon, Pluto, count };
struct World {
    const char *name, *map;
    int parent;
    double radius, orbit, longitude, tilt, meridian, seconds;
};
// Mean km, staged orbital longitude and projected pole tilt (radians).
// Planets measure longitude from -X, satellites from +Z.
constexpr World worlds[]={
    {"Sun","",Sun,695700,0,0,0,0,30},
    {"Mercury","mercury",Sun,2439.7,57909050,.14,.04,1.2,23},
    {"Venus","venus_atmosphere",Sun,6051.8,108208000,.32,-.05,.3,23},
    {"Earth","earth_daymap",Sun,6371,149597871,.17,-.409,-.75,32},
    {"Moon","moon",Earth,1737.4,384400,.39,.12,0,22},
    {"Mars","mars",Sun,3389.5,227939200,.36,.44,2.4,26},
    {"Phobos","mar1kuu2",Mars,11.1,9376,-.21,.36,.2,17},
    {"Deimos","mar2kuu2",Mars,6.2,23463,.35,.2,1.4,17},
    {"Ceres","ceres",Sun,469.7,413690000,.19,.07,.3,23},
    {"Jupiter","jupiter",Sun,69911,778570000,.3,.055,.02,31},
    {"Io","jup1vss2",Jupiter,1821.6,421700,.31,.03,-.81,24},
    {"Europa","jup2vss2",Jupiter,1560.8,671100,.72,.04,2.6,22},
    {"Ganymede","jup3vss2",Jupiter,2634.1,1070400,.25,.02,2.,21},
    {"Callisto","jup4vss2",Jupiter,2410.3,1882700,.74,.04,-1.12,21},
    {"Saturn","saturn",Sun,58232,1433530000,.12,.466,0,34},
    {"Enceladus","sat2vss2",Saturn,252.1,238020,.31,.46,-.39,23},
    {"Rhea","sat5vss2",Saturn,763.8,527100,.76,.46,.3,20},
    {"Titan","",Saturn,2574.7,1221870,.32,.46,.1,26},
    {"Uranus","uranus",Sun,25362,2872460000,.33,1.71,.4,26},
    {"Miranda","ura5vuu2",Uranus,235.8,129900,.36,-1.44,.2,20},
    {"Neptune","neptune",Sun,24622,4495060000,.23,-.49,.3,27},
    {"Triton","nep1vuu2",Neptune,1353.4,354760,.39,.16,.74,23},
    {"Charon","",Pluto,606,19596,.32,.4,1.,20},
    {"Pluto","pluto",Sun,1188.3,5906380000,.37,.26,.58,32}
};
static_assert(sizeof(worlds)/sizeof(World)==count);
inline V center(int i){
    const World& w=worlds[i];
    double a=w.longitude;
    if(!w.parent)return V{-cos(a),0,-sin(a)}*w.orbit;
    double tilt=worlds[w.parent].tilt;
    return center(w.parent)+V{sin(a)*cos(tilt),-sin(a)*sin(tilt),cos(a)}*w.orbit;
}
inline double start(int i){
    double t=0;
    for(int k=0;k<i;k++)t+=worlds[k].seconds;
    return t;
}
struct Shot {
    double yaw,pitch,roll,pan,lift,distance;
};
inline Shot orbit(int i,double u){
    bool moon=worlds[i].parent!=Sun;
    bool rings=i==Saturn || i==Uranus;
    double side=(i%2?1.:-1.),s=sin(3.141592653589793*u);
    double yaw=moon?worlds[i].longitude+(.61-.56*u):1.12-1.63*u;
    if(i==Earth)yaw=1.01-1.92*u;
    if(i==Neptune||i==Venus)yaw=.07+1.14*u;
    if(i==Ceres||i==Mars)yaw=1.31-1.24*u;
    if(i==Io||i==Europa)yaw+=.086*s;
    if(i==Phobos)yaw=.6-.88*u;
    if(i==Miranda)yaw=1.08-.64*u;
    if(i==Pluto)yaw=.99-.58*u;
    double pitch=.18*side*cos(3.3*u)+.095*sin(3.*u+i);
    if(i==Jupiter)pitch=.38-.65*u;
    if(i==Uranus)pitch=-.28+.46*u;
    if(i==Moon||i==Ceres)pitch=-.48+.77*u;
    if(i==Saturn)pitch=.13+.26*u;
    if(i==Triton)pitch=.37-.13*u;
    if(i==Pluto)pitch=.40-.04*u;
    double r=rings?9.-5.6*u:6.3-4.35*u;
    if(i==Sun)r=4.2-2.82*u;
    if(i==Pluto)r=6.6-3.6*u;
    double lift=i==Sun?.63:i==Pluto?0.:rings?.06:.29*side;
    return {yaw,pitch,.13*side*(1.-2.*u),moon?.14*s:.106*s*side,lift*u*u,r*worlds[i].radius};
}
inline Camera flight(int i,double phase){
    // Ease out of the local arc, climb logarithmically over the separation,
    // then approach the next body on its incoming sightline.
    double arc=i==Pluto?1.:.67;
    Shot a=orbit(i,ease(phase/arc));
    V target=center(i);
    if(phase>arc){
        if(phase>=1.)return flight(i+1,0);
        Shot b=orbit(i+1,0);
        V delta=center(i+1)-target;
        double t=(phase-arc)/(1.-arc),m=ease((t-.29)/.42);
        double high=std::max({a.distance,b.distance,delta.length()*.73});
        auto mix=[&](double x,double y){return x+(y-x)*m;};
        double r=t<.5?a.distance:b.distance;
        double climb=ease(1.-std::abs(2.*t-1.));
        a={mix(a.yaw,b.yaw),mix(a.pitch,b.pitch)+.53*climb,mix(a.roll,b.roll),
           mix(a.pan,b.pan),mix(a.lift,b.lift),r*exp(log(high/r)*climb)};
        target=target+delta*m;
    }
    V view{sin(a.yaw)*cos(a.pitch),sin(a.pitch),cos(a.yaw)*cos(a.pitch)};
    Camera c(target+view*a.distance,target,a.roll,43.);
    c.turn(a.pan,a.lift);
    return c;
}
inline double clearance(int i){
    // Bound the longest axis of the two elongated Martian satellites.
    return worlds[i].radius*((i==Phobos||i==Deimos)?1.21:1.);
}
inline void move(Camera& cam,V& drift,V request,double throttle,double dt){
    double limit=1.e15;
    for(int i=0;i<count;i++){
        double r=clearance(i);
        limit=std::min(limit,std::max(.012*r,(cam.pos-center(i)).length()-.998*r));
    }
    drift=drift+(request.unit()*(limit*.38*throttle)-drift)*(1.-exp(-6.*dt));
    if(drift.length()*dt>limit*.25)drift=drift.unit()*(limit*.25/dt);
    cam.pos=cam.pos+drift*dt;
    for(int i=0;i<count;i++){
        V p=cam.pos-center(i);
        double r=clearance(i)*1.015;
        if(p.length()<r)cam.pos=center(i)+p.unit()*r;
    }
}
}

inline const char* shotName(int id){return id<countScenes?names[id]:sol::worlds[id-countScenes].name;}
inline double secondsFor(int id){return id<countScenes?duration[id]:sol::worlds[id-countScenes].seconds;}
inline Camera pose(int id,double phase){return id<countScenes?flight(id,phase):sol::flight(id-countScenes,phase);}
