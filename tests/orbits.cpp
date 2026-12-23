#include "../orbits.h"
#include <cassert>
#include <iostream>

int main(){
    int jovian=0,saturnian=0;
    for(int body=1;body<sol::count;body++){
        const auto& w=sol::worlds[body];
        jovian+=w.parent==sol::Jupiter;saturnian+=w.parent==sol::Saturn;
        for(bool aligned:{false,true}){
            auto circle=orbits::circle(body,aligned);
            V center=aligned?light::center(body):sol::center(body);
            double angle=aligned&&w.parent==sol::Sun&&body!=sol::Ceres?0.:w.longitude;
            assert((circle.point(angle)-center).length()<.00001);
            assert(std::abs(circle.u.dot(circle.v))<1e-12);
            V normal=circle.u.cross(circle.v);
            Camera camera(circle.origin+(normal*3.+circle.u*.3)*circle.radius,circle.origin,0.,60.);
            auto segments=orbits::project(circle,camera,1920,1080);
            assert(segments.size()>32 && segments.size()<4096);
            for(const auto& line:segments){
                for(V p:{line.a,line.b}){
                    assert(std::isfinite(p.x)&&std::isfinite(p.y)&&p.z>=.999);
                    assert(std::abs(p.x/p.z)<camera.lens*1920/1080*1.005);
                    assert(std::abs(p.y/p.z)<camera.lens*1.005);
                }
            }
            // Cross a giant orbit's near plane without singular projections.
            for(double offset:{-10.,0.,10.}){
                V position=circle.point(.1)+normal*offset;
                Camera grazing(position,position+circle.v,0.,58.);
                auto close=orbits::project(circle,grazing,1280,720);
                assert(close.size()<8192);
                for(const auto& line:close)assert(line.a.z>=.999 && line.b.z>=.999);
            }
        }
    }
    assert(jovian==4 && saturnian==3);
    // A foreshortened circle can look straight in 2D while a coarse chord has
    // the wrong depth. Check against the actual 3D circle around Mercury.
    double worst=0.;
    for(double dt:{-10.,.08,10.,60.}){
        Camera camera=light::flight((light::route().encounters[1]+dt)/light::seconds);
        auto circle=orbits::circle(sol::Mercury,true);
        auto segments=orbits::project(circle,camera,1280,720);
        int checked=0;
        for(int i=0;i<30000;i++){
            V delta=circle.point(2.*orbits::pi*i/30000.)-camera.pos;
            V point{delta.dot(camera.right),delta.dot(camera.up),delta.dot(camera.front)};
            if(point.z<1. || std::abs(point.x/point.z)>.97*camera.lens*1280/720 ||
               std::abs(point.y/point.z)>.97*camera.lens)continue;
            double error=1e100;
            for(const auto& line:segments){
                V direction=line.b-line.a;
                double u=std::clamp((point-line.a).dot(direction)/direction.dot(direction),0.,1.);
                error=std::min(error,(point-line.a-direction*u).length());
            }
            double pixels=error/(2.*camera.lens*point.z/720.);
            worst=std::max(worst,pixels);checked++;
        }
        assert(checked>1000);
    }
    std::cout<<"Worst 3D orbit chord error: "<<worst<<" pixel footprints.\n"<<std::flush;
    assert(worst<.3);
    std::cout<<"Orbit checks passed: all 23 guides, body alignment, adaptive projection and near-plane clipping.\n";
}
