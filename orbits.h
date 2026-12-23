#pragma once
#include "light.h"

namespace orbits {
constexpr double pi=3.141592653589793;
struct Circle {
    V origin,u,v;
    double radius;
    V point(double angle)const{return origin+(u*cos(angle)+v*sin(angle))*radius;}
};
inline Circle circle(int body,bool aligned){
    const auto& w=sol::worlds[body];
    if(w.parent!=sol::Sun){
        double tilt=sol::worlds[w.parent].tilt;
        return {aligned?light::center(w.parent):sol::center(w.parent),{0,0,1},{cos(tilt),-sin(tilt),0},w.orbit};
    }
    // Representative inclinations (NASA Planetary Fact Sheet); all nodes in the
    // aligned flight lie on the -X departure axis. Circles are schematic.
    double degrees=0.;
    if(aligned)switch(body){
        case sol::Mercury:degrees=7.;break;case sol::Venus:degrees=3.4;break;
        case sol::Mars:degrees=1.8;break;case sol::Jupiter:degrees=1.3;break;
        case sol::Saturn:degrees=2.5;break;case sol::Uranus:degrees=.8;break;
        case sol::Neptune:degrees=1.8;break;case sol::Pluto:degrees=17.2;break;
    }
    double tilt=degrees*pi/180.;
    return {{},{-1,0,0},{0,sin(tilt),-cos(tilt)},w.orbit};
}
inline V tint(int body){
    if(sol::worlds[body].parent!=sol::Sun)body=sol::worlds[body].parent;
    switch(body){
    case sol::Mercury:return {.34,.21,.12};case sol::Venus:return {.32,.27,.15};
    case sol::Earth:return {.11,.25,.34};case sol::Mars:return {.34,.15,.11};
    case sol::Jupiter:return {.29,.23,.17};case sol::Saturn:return {.32,.27,.17};
    case sol::Uranus:return {.13,.29,.28};case sol::Neptune:return {.12,.19,.34};
    case sol::Pluto:return {.25,.19,.30};default:return {.19,.22,.24};
    }
}
struct Segment { V a,b; };
// Positions in camera space, still doubles in km. Clip before converting to
// GPU floats, including the near plane when the camera crosses an orbit.
inline bool clip(V& a,V& b,double horizontal,double vertical){
    double first=0.,last=1.;V delta=b-a;
    auto plane=[&](double start,double end){
        if(start<0. && end<0.)return false;
        if(start<0.)first=std::max(first,start/(start-end));
        if(end<0.)last=std::min(last,start/(start-end));
        return first<=last;
    };
    if(!plane(a.z-1.,b.z-1.)||!plane(a.z*horizontal+a.x,b.z*horizontal+b.x)||
       !plane(a.z*horizontal-a.x,b.z*horizontal-b.x)||!plane(a.z*vertical+a.y,b.z*vertical+b.y)||
       !plane(a.z*vertical-a.y,b.z*vertical-b.y))return false;
    b=a+delta*last;a=a+delta*first;return true;
}
inline std::vector<Segment> project(const Circle& orbit,const Camera& cam,int width,int height){
    std::vector<Segment> result;
    double horizontal=cam.lens*width/height,vertical=cam.lens;
    auto local=[&](V p){V d=p-cam.pos;return V{d.dot(cam.right),d.dot(cam.up),d.dot(cam.front)};};
    V origin=local(orbit.origin);
    if(origin.z+orbit.radius<1.)return result;
    // Fade/filtering of unresolved whole orbits is handled by the renderer.
    auto outside=[&](V p,double radius){
        return p.z+radius<1. || std::abs(p.x)>p.z*horizontal+radius*sqrt(1.+horizontal*horizontal) ||
            std::abs(p.y)>p.z*vertical+radius*sqrt(1.+vertical*vertical);
    };
    if(outside(origin,orbit.radius))return result;
    auto screen=[&](V p){return V{p.x/p.z*height/(2.*cam.lens),p.y/p.z*height/(2.*cam.lens),0};};
    auto subdivide=[&](auto&& self,double a,double b,V pa,V pb,int depth)->void{
        double mid=(a+b)*.5;V pm=local(orbit.point(mid));
        double bound=2.*orbit.radius*sin((b-a)*.25);
        if(outside(pm,bound))return;
        // Screen curvature alone is insufficient for edge-on arcs: a very
        // long chord can project onto the right line but have the wrong depth.
        double sagitta=2.*orbit.radius*pow(sin((b-a)*.25),2.);
        double nearest=std::max(1.,std::min(pa.z,pb.z)-sagitta);
        bool split=std::min({pa.z,pb.z,pm.z})<1. || sagitta>.15*2.*cam.lens*nearest/height;
        if(!split){
            V start=screen(pa),end=screen(pb),middle=screen(pm),delta=end-start;
            double t=std::clamp((middle-start).dot(delta)/std::max(1e-20,delta.dot(delta)),0.,1.);
            split=(middle-start-delta*t).length()>.2;
        }
        if(split&&depth<22){self(self,a,mid,pa,pm,depth+1);self(self,mid,b,pm,pb,depth+1);}
        else if(clip(pa,pb,horizontal*1.004,vertical*1.004))result.push_back({pa,pb});
    };
    for(int i=0;i<32;i++){
        double a=2.*pi*i/32.,b=2.*pi*(i+1)/32.;
        subdivide(subdivide,a,b,local(orbit.point(a)),local(orbit.point(b)),0);
    }
    return result;
}
}
