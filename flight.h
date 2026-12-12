#pragma once
#include <algorithm>
#include <cmath>

struct V {
    double x=0, y=0, z=0;
    V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; }
    V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; }
    V operator*(double w) const { return {x*w,y*w,z*w}; }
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
};
constexpr int countScenes=5;
constexpr const char* names[]={"star","nebula","galaxy","hole","drift"};
constexpr double duration[]={40,48,56,52,35};
constexpr double speed[]={0.28,0.6,0.16,4.,0.48};
inline Camera flight(int scene,double phase) {
    double t=0.26*phase+0.74*ease(phase);
    switch(scene) {
    case 0: {
        double a=-.62+t*1.56, d=4.85-3.57*ease(t*1.22);
        V radial{sin(a),0,cos(a)};
        V pos=radial*d+V{0,.24-.14*t,0};
        Camera c(pos,{0,0,0},-.24+.32*t,46);
        c.turn(-.13+.1*t, .89*asin(1/pos.length())*ease(t*1.5));
        return c;
    }
    case 1: {
        V p={-.96+1.64*t,.28*sin(5*t)-.18,4.8-7.9*t};
        return {p,p+V{.28-.47*t,.14-.22*t,-1},.23-.46*t,59};
    }
    case 2: {
        double a=-.58+1.13*t, d=3.72*exp(-2.64*t);
        double y=d*(.44+.34*sin(4.3*t))-.112*t;
        V p={d*sin(a)+.24*t,y,d*cos(a)};
        return {p,{.14*t,.012+.064*ease((t-.69)/.31),.08*t},-.35+.54*t,45};
    }
    case 3: {
        double a=-1.72+3.85*t, d=33-17*sin(2.95*t);
        V p={d*sin(a),d*(.28+.216*cos(5.50*t)),d*cos(a)};
        Camera c(p,{0,0,0},.135-.31*t,41);
        c.turn(.085*cos(4*t),-.025);
        return c;
    }
    default: {
        V p={-3.4+10.35*t,.5-.92*t,6.6-4.75*t};
        return {p,p+V{.03-.21*t,.11+.09*t,-1},-.21+.13*t,54};
    }
    }
}
