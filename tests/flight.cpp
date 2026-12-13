#include "../system.h"
#include <cassert>
#include <iostream>

int main(){
    Camera end=flight(0,1.),start=flight(1,0.);
    assert((end.pos-start.pos).length()<1e-12);
    assert((end.front-start.front).length()<1e-12);
    assert((end.up-start.up).length()<1e-12);
    assert(std::abs(end.lens-start.lens)<1e-12);

    Camera cloudEnd=flight(1,1.),diskStart=flight(2,0.);
    assert(overlapAfter(1)==0.);
    assert((cloudEnd.pos-diskStart.pos).length()<1e-9);
    assert((cloudEnd.front-diskStart.front).length()<1e-10);
    assert((cloudEnd.up-diskStart.up).length()<1e-10);
    assert(std::abs(cloudEnd.lens-diskStart.lens)<1e-12);
    assert((diskPosition(nucleus)).length()<1e-12);
    assert((cloudPosition(diskPosition(host))-host).length()<1e-12);
    Camera last=cloudFlight(crossingSeconds);
    for(int i=1;i<=1800;++i){
        Camera c=cloudFlight(crossingSeconds+i/60.);
        assert(c.front.dot(last.front)>.9999);
        assert((c.pos-last.pos).length()<.012*std::max(1.,last.pos.length()));
        last=c;
    }

    double previous=0.;
    for(int i=0;i<=1200;++i){
        Camera c=stellarFlight(encounterSeconds+i/60.);
        V delta=host-c.pos;
        assert(delta.length()>previous);
        previous=delta.length();
        // Even at the tightest framing, some of the disk has to remain visible.
        double separation=acos(std::clamp(delta.unit().dot(c.front),-1.,1.));
        assert(separation<atan(c.lens)+asin(stellarRadius/previous));
    }
    // Simulate focus from a 180-degree turn, then Shift+W across seven decades.
    for(double dt : {1./144.,1./60.,1./24.,.075}){
        Camera c(cloudEntry,cloudEntry+(cloudEntry-host),.6,59);
        for(double t=0.;t<6.;t+=dt)c.focus(host,dt);
        assert(c.front.dot((host-c.pos).unit())>.999999);
        V drift;
        for(double t=0.;t<25.;t+=dt){
            c.focus(host,dt);
            moveCloudCamera(c,drift,c.front,5.,dt);
            assert((host-c.pos).length()>stellarRadius);
            assert(std::abs(c.front.dot(c.up))<1e-12);
        }
        assert((host-c.pos).length()<stellarRadius*1.016);
        for(double t=0.;t<25.;t+=dt){
            c.focus(host,dt);
            moveCloudCamera(c,drift,c.front*(-1.),5.,dt);
        }
        assert((host-c.pos).length()>1.);
        // Return from the outside of the disk using the host lock.
        c=diskStart;
        drift={};
        for(double t=0.;t<5.;t+=dt)c.focus(host,dt);
        for(double t=0.;t<45.;t+=dt){
            c.focus(host,dt);
            moveCloudCamera(c,drift,c.front,5.,dt);
            assert((c.pos-host).length()>stellarRadius);
        }
        assert((c.pos-host).length()<stellarRadius*1.016);
    }
    for(int i=0;i<sol::count;i++){
        int id=countScenes+i;
        Camera prev=pose(id,0);
        for(int j=1;j<=2000;j++){
            Camera c=pose(id,j/2000.);
            if(!(c.front.dot(prev.front)>.999))
                std::cerr<<shotName(id)<<" "<<j<<" "<<c.front.dot(prev.front)<<std::endl;
            assert(c.front.dot(prev.front)>.999);
            assert(std::abs(c.front.dot(c.up))<1e-10);
            for(int k=0;k<sol::count;k++)
                assert((c.pos-sol::center(k)).length()>sol::worlds[k].radius);
            prev=c;
        }
        if(i!=sol::Pluto){
            Camera next=pose(id+1,0);
            assert((prev.pos-next.pos).length()<1e-8);
            assert((prev.up-next.up).length()<1e-8);
        }
        Camera c=pose(id,.31);
        V drift;
        for(int k=0;k<200;k++){
            sol::move(c,drift,(sol::center(i)-c.pos).unit(),500.,.075);
            assert((c.pos-sol::center(i)).length()>sol::worlds[i].radius);
        }
    }
    std::cout<<"Flight checks passed. Solar tour: "<<sol::start(sol::count)<<" seconds.\n";
}
