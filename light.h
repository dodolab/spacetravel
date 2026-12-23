#pragma once
#include "system.h"
#include <array>
#include <vector>

namespace light {
constexpr int scene=countScenes+sol::count;
constexpr double c=299792.458,au=149597870.7,seconds=6.*3600.;
constexpr int bodies[]={sol::Sun,sol::Mercury,sol::Venus,sol::Earth,sol::Mars,
                        sol::Jupiter,sol::Saturn,sol::Uranus,sol::Neptune,sol::Pluto};
constexpr int count=int(sizeof(bodies)/sizeof(bodies[0]));
// Only this mode aligns the planetary nodes along the departure axis. Satellite
// offsets and sizes are shared with the short tour, whose staging is unchanged.
inline V center(int body){
    const auto& w=sol::worlds[body];
    if(body==sol::Ceres)return sol::center(body);
    if(w.parent==sol::Sun)return {-w.orbit,0,0};
    return center(w.parent)+(sol::center(body)-sol::center(w.parent));
}
struct Route {
    static constexpr int subdivisions=512;
    struct Sample { double distance,u; };
    std::vector<Sample> samples;
    std::array<double,count> encounters{};
    double length=0.;
    static double width(int body){return std::clamp(sol::worlds[body].orbit*.02,3000000.,40000000.);}
    static double clearance(int body){
        return sol::worlds[body].radius*(body==sol::Saturn?3.4:body==sol::Uranus?3.:2.2);
    }
    static double coastStart(int i){return i?sol::worlds[bodies[i]].orbit:sol::worlds[sol::Sun].radius*1.8;}
    static double coastHeight(double x,bool derivative=false){
        for(int i=0;i<count-1;i++){
            double start=coastStart(i),gap=sol::worlds[bodies[i+1]].orbit-start,t=(x-start)/gap;
            if(t>0. && t<1.){
                double q=t*(1.-t);
                // A gentle height offset supplies parallax without changing
                // the fixed rear view. It vanishes smoothly at every flyby.
                return derivative?.004*192.*q*q*(1.-2.*t):.004*gap*64.*q*q*q;
            }
        }
        return 0.;
    }
    static V curve(double x){
        double offset=0.;
        for(int i=1;i<count;i++){
            int body=bodies[i];double t=(x-sol::worlds[body].orbit)/width(body);
            if(std::abs(t)<1.){double q=1.-t*t;offset+=clearance(body)*q*q*q;}
        }
        return {-x,coastHeight(x)+offset*.5,-offset*.8660254037844386};
    }
    static V derivative(double x){
        double offset=0.;
        for(int i=1;i<count;i++){
            int body=bodies[i];double span=width(body),t=(x-sol::worlds[body].orbit)/span;
            if(std::abs(t)<1.){double q=1.-t*t;offset-=6.*clearance(body)*t*q*q/span;}
        }
        return {-1.,coastHeight(x,true)+offset*.5,-offset*.8660254037844386};
    }
    Route(){
        double start=sol::worlds[sol::Sun].radius*1.8;
        samples.reserve(3*subdivisions*(count-1)+count+1);samples.push_back({0.,start});
        V previous=curve(start);
        auto append=[&](double x){
            V p=curve(x);length+=(p-previous).length();samples.push_back({length,x});previous=p;
        };
        for(int i=1;i<count;i++){
            int body=bodies[i];double radius=sol::worlds[body].orbit,span=width(body);
            double coast=samples.back().u;
            for(int j=1;j<=subdivisions;j++)append(coast+(radius-span-coast)*j/subdivisions);
            for(int j=1;j<=2*subdivisions;j++){
                append(radius-span+2.*span*j/(2*subdivisions));
                if(j==subdivisions)encounters[i]=length/c;
            }
        }
        // Continue beyond Pluto to complete six hours, without adding detours.
        append(samples.back().u+c*seconds-length);
    }
    V position(double time)const{
        double distance=std::clamp(time,0.,seconds)*c;
        auto b=std::lower_bound(samples.begin(),samples.end(),distance,
            [](const Sample& s,double d){return s.distance<d;});
        if(b==samples.begin())return curve(samples.front().u);
        if(b==samples.end())return curve(samples.back().u);
        const auto& a=*(b-1);
        double f=(distance-a.distance)/(b->distance-a.distance),u=a.u+(b->u-a.u)*f;
        V start=curve(a.u),chord=curve(b->u)-start,direction=chord.unit();
        for(int i=0;i<2;i++){
            double error=(curve(u)-start).dot(direction)-f*chord.length();
            u=std::clamp(u-error/derivative(u).dot(direction),a.u,b->u);
        }
        return curve(u);
    }
};
inline const Route& route(){static const Route value;return value;}
inline double advance(double phase,double wallSeconds,double rate){return std::clamp(phase+wallSeconds*rate/seconds,0.,1.);}
inline int next(double time){
    const auto& events=route().encounters;
    return std::clamp(int(std::upper_bound(events.begin(),events.end(),time)-events.begin()),1,count-1);
}
inline int tracked(double time){
    const auto& events=route().encounters;
    return std::clamp(int(std::upper_bound(events.begin(),events.end(),time)-events.begin())-1,0,count-1);
}
inline double previewTime(int i){
    int body=bodies[i];double radii=body==sol::Saturn||body==sol::Uranus?8.:6.;
    return route().encounters[i]+(i?sol::worlds[body].radius*radii/c:0.);
}
inline int adjacent(double time,int step){
    std::array<double,count> stops;
    for(int i=0;i<count;i++)stops[i]=previewTime(i);
    int index=step>0?int(std::upper_bound(stops.begin(),stops.end(),time+.1)-stops.begin()):
                     int(std::lower_bound(stops.begin(),stops.end(),time-.1)-stops.begin())-1;
    return std::clamp(index,0,count-1);
}
inline Camera flight(double phase){
    V p=route().position(std::clamp(phase,0.,1.)*seconds);
    // Dolly backwards: no target changes, yaw, banking or optical zoom.
    return Camera(p,p+V{1,0,0},0.,58.);
}
inline double spin(int body){
    // Sidereal periods in days; signs retain retrograde rotation.
    double days=0.;
    switch(body){
    case sol::Mercury:days=58.646;break;case sol::Venus:days=-243.018;break;
    case sol::Earth:days=.99726968;break;case sol::Mars:days=1.02595675;break;
    case sol::Jupiter:days=.41354;break;case sol::Saturn:days=.44401;break;
    case sol::Uranus:days=-.71833;break;case sol::Neptune:days=.67125;break;
    case sol::Pluto:days=-6.38723;break;default:days=27.3217;
    }
    return 6.283185307179586/(days*86400.);
}
}
inline const char* shotName(int id){return id==light::scene?"light-speed":id<countScenes?names[id]:sol::worlds[id-countScenes].name;}
inline double secondsFor(int id){return id==light::scene?light::seconds:id<countScenes?duration[id]:sol::worlds[id-countScenes].seconds;}
inline Camera pose(int id,double phase){return id==light::scene?light::flight(phase):id<countScenes?flight(id,phase):sol::flight(id-countScenes,phase);}
