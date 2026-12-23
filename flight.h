#pragma once
#include <algorithm>
#include <cmath>

struct V {
    double x=0, y=0, z=0;
    V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; }
    V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; }
    V operator*(double w) const { return {x*w,y*w,z*w}; }
    double dot(V b) const { return x*b.x+y*b.y+z*b.z; }
    V cross(V b) const { return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x}; }
    double length() const { return sqrt(x*x+y*y+z*z); }
    V unit() const { return *this*(1/std::max(length(),1e-12)); }
};
inline double ease(double v) {
    v=std::clamp(v,0.,1.);
    return v*v*(3-2*v);
}
struct Camera {
    V pos,front,right,up;
    double lens;
    Camera(V p,V target,double roll,double fov):pos(p),front((target-p).unit()) {
        V r=front.cross({0,1,0}).unit();
        right=r*cos(roll)+r.cross(front)*sin(roll);
        up=right.cross(front);
        lens=tan(fov*0.00872664626);
    }
    void turn(double yaw,double pitch) {
        front=front*cos(yaw)+right*sin(yaw);
        right=front.cross(up).unit();
        front=front*cos(pitch)+up*sin(pitch);
        up=right.cross(front).unit();
    }
    void focus(V target,double dt) {
        V to=target-pos;
        if(to.length()<1e-12)return;
        V axis=front.cross(to.unit());
        double angle=atan2(axis.length(),front.dot(to.unit()));
        // Rotate the basis together to retain roll, even when crossing a pole.
        axis=axis.length()<1e-12?up:axis.unit();
        double step=std::min(1.25*dt,angle*(1.-exp(-6.*dt)));
        auto rotate=[&](V v){
            return v*cos(step)+axis.cross(v)*sin(step)+axis*(axis.dot(v)*(1.-cos(step)));
        };
        front=rotate(front).unit();
        right=front.cross(rotate(up)).unit();
        up=right.cross(front);
    }
};
constexpr int countScenes=5;
constexpr const char* names[]={"star","nebula","galaxy","hole","drift"};
constexpr double duration[]={60,78,56,240,35};
constexpr double speed[]={0.28,0.6,0.16,4.,0.48};
constexpr V host{.36,.49,1.23};
constexpr V planet{.1,-.53,-1.};
constexpr double stellarRadius=1e-7; // cloud units; subtract in double before converting to floats
constexpr double encounterSeconds=40;
constexpr double crossingSeconds=48;
constexpr double diskScale=2500.; // cloud units per galactic disk unit
constexpr V cloudAnchor{.247,.008,.601}; // r=0.65, on the default logarithmic spiral
constexpr V nucleus=V{-cloudAnchor.x*diskScale,-cloudAnchor.y*diskScale,-cloudAnchor.z*diskScale};
inline V diskPosition(V pos){return cloudAnchor+pos*(1./diskScale);}
inline V cloudPosition(V pos){return (pos-cloudAnchor)*diskScale;}
constexpr V cloudEntry{-.96,-.18,4.8};
constexpr V entryHeading{.28,.14,-1};
// The black-hole flight closes on itself instead of dissolving into drift.
constexpr bool loopsScene(int scene){return scene==3;}
constexpr double overlapAfter(int scene){return scene<2||loopsScene(scene)?0.:3.6;}
constexpr V focusTarget(int scene){return scene<2?host:scene==2?nucleus:scene==4?planet:V{};}
inline void advanceDeepSpace(int& scene,double& phase,double& clock){
    if(phase<1.)return;
    if(loopsScene(scene))phase-=floor(phase);
    else{
        clock=overlapAfter(scene)+(phase-1.)*duration[scene];
        scene=(scene+1)%countScenes;
        phase=clock/duration[scene];
    }
}

inline void moveCloudCamera(Camera& cam,V& drift,V request,double throttle,double dt){
    // Cap displacement as well as target speed: inertial drift from the cloud
    // must not carry the camera through a star just 10^-7 cloud units across.
    double distance=(cam.pos-host).length();
    double cruise=std::min(.6,distance*.22)+std::max(0.,distance-6.)*.22;
    double speedLimit=std::min(.16*diskScale,cruise)*throttle;
    drift=drift+(request.unit()*speedLimit-drift)*(1-exp(-6*dt));
    if(drift.length()*dt>distance*.2)drift=drift.unit()*(distance*.2/dt);
    cam.pos=cam.pos+drift*dt;
    V offset=cam.pos-host;
    if(offset.length()<stellarRadius*1.015){
        V normal=offset.unit();
        cam.pos=host+normal*(stellarRadius*1.015);
        drift=drift-normal*std::min(0.,drift.dot(normal));
    }
}

inline Camera stellarFlight(double seconds){
    double phase=std::min(1.,seconds/encounterSeconds);
    double t=.26*phase+.74*ease(phase);
    double a=-.62+t*1.56, d=4.85-3.57*ease(t*1.22);
    V local=V{sin(a),0,cos(a)}*d+V{0,.24-.14*t,0};
    double departure=ease((seconds-encounterSeconds)/(duration[0]-encounterSeconds));
    V outward=cloudEntry-host;
    // Recenter on the limb, then keep the star in frame through the change of scale.
    double recenter=ease(departure/.26);
    V direction=(local.unit()*(1.-departure)+outward.unit()*departure).unit();
    double radius=local.length()*stellarRadius;
    radius*=exp(departure*log(outward.length()/radius));
    V pos=host+direction*radius;
    double align=ease((departure-.67)/.33);
    V view=direction*(align-1.)+entryHeading.unit()*align;
    double roll=-.24+.32*t;
    Camera c(pos,pos+view,roll+(.23-roll)*departure,46+13*departure);
    double apparentRadius=asin(std::min(1.,stellarRadius/radius));
    double pan=sin(3.141592653589793*departure);
    c.turn((-.13+.1*t)*(1.-recenter)+.165*pan,
           .89*apparentRadius*ease(t*1.5)*(1.-recenter)-.07*pan);
    return c;
}

inline Camera galaxyFlight(double phase){
    double t=(.26*phase+.74*ease(phase))*ease(phase/.07);
    double a=-.58+1.13*t, d=3.72*exp(-2.64*t);
    double y=d*(.44+.34*sin(4.3*t))-.112*t;
    V p={d*sin(a)+.24*t,y,d*cos(a)};
    V target={.14*t,.012+.064*ease((t-.69)/.31),.08*t};
    return {cloudPosition(p),cloudPosition(target),-.35+.54*t,45};
}
inline Camera cloudFlight(double seconds){
    double phase=std::min(seconds/crossingSeconds,1.);
    double t=(.26*phase+.74*ease(phase))*ease(phase/.12);
    t+=.26*(1.-phase)*ease((phase-.90)/.10);
    V p=cloudEntry+V{1.64*t,.28*sin(5*t),-7.9*t};
    V heading=(entryHeading+V{-.47*t,-.22*t,0}).unit();
    double roll=.23-.46*t;
    if(seconds<=crossingSeconds)return {p,p+heading,roll,59};

    // Swing out above the dust, keeping the cloud in view until the disk dominates.
    Camera end=galaxyFlight(0);
    double u=ease((seconds-crossingSeconds)/(duration[1]-crossingSeconds));
    double distance=2.*expm1(u*log1p((end.pos-p).length()*.5));
    V offset=(end.pos-p).unit();
    V dir=(offset+V{-.34,.52,-.32}*sin(3.141592653589793*u)).unit();
    p=p+dir*distance;
    double track=ease(u/.38),wide=ease((u-.43)/.57);
    V look=(heading*(1.-track)-dir*track).unit()*(1.-wide)+end.front*wide;
    return {p,p+look,roll-.12*u+.27*sin(3.141592653589793*u),59-14*u};
}
inline Camera blackHoleFlight(double phase){
    // Periodic cubic B-spline: position, framing and their first two derivatives
    // agree at the seam. Log distance gives a gradual photographic dolly.
    struct Shot { double distance,pitch,roll,fov,pan,lift; };
    static constexpr Shot shots[]={
        {42,.22,-.42,41, .015, .015}, // diagonal silhouette
        {29,.16,-.32,38, .025, .025},
        {17,.13,-.15,32,-.055, .065}, // approach the upper lensed branch
        {9.2,.12, .12,23,-.185, .175}, // macro: shadow edge and hot filaments
        {12.5,.11,.22,30,-.115, .050},
        {25,.12, .39,40, .015,-.015}, // pull back along the disk
        {44,.26, .48,43, .020, .010}, // reverse diagonal, whole disk
        {28,.24, .26,37, .025, .025},
        {15,.16, .02,29, .145, .110}, // opposite side of the photon ring
        {9.8,.12,-.20,24, .205,-.085}, // low pass through dust and filaments
        {17,.13,-.39,33, .090,-.040},
        {30,.18,-.46,40, .020, .005}
    };
    constexpr int n=int(sizeof(shots)/sizeof(shots[0]));
    double loop=phase-floor(phase),u=loop*n;
    int k=int(floor(u));
    double t=u-k,s=1.-t;
    double weights[]={s*s*s/6.,(3*t*t*t-6*t*t+4)/6.,
                      (-3*t*t*t+3*t*t+3*t+1)/6.,t*t*t/6.};
    Shot a{};
    for(int i=0;i<4;i++){
        const auto& b=shots[(k+i+n-1)%n];
        double w=weights[i];
        a.distance+=w*log(b.distance);a.pitch+=w*b.pitch;
        a.roll+=w*b.roll;a.fov+=w*b.fov;a.pan+=w*b.pan;a.lift+=w*b.lift;
    }
    double yaw=-1.85+6.283185307179586*loop,r=exp(a.distance);
    V p={r*cos(a.pitch)*sin(yaw),r*sin(a.pitch),r*cos(a.pitch)*cos(yaw)};
    Camera c(p,{},a.roll,a.fov);
    c.turn(a.pan,a.lift);
    return c;
}
inline Camera flight(int scene,double phase) {
    double t=0.26*phase+0.74*ease(phase);
    switch(scene) {
    case 0:return stellarFlight(phase*duration[0]);
    case 1:return cloudFlight(phase*duration[1]);
    case 2:return galaxyFlight(phase);
    case 3:return blackHoleFlight(phase);
    default: {
        V p={-3.4+10.35*t,.5-.92*t,6.6-4.75*t};
        return {p,p+V{.03-.21*t,.11+.09*t,-1},-.21+.13*t,54};
    }
    }
}
