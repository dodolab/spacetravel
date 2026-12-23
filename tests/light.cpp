#include "../light.h"
#include <cassert>
#include <iomanip>
#include <iostream>

int main(){
    const auto& route=light::route();
    assert(std::abs(route.length-light::c*21600.)<.01);
    assert(std::abs(light::au/light::c-499.004783836)<1e-8);
    assert(route.encounters.back()>5.4*3600. && route.encounters.back()<5.6*3600.);
    Camera lastCamera=light::flight(0.);
    double worst=0.;
    for(int t=1;t<21600;t++){
        // Instantaneous speed: a one-second chord cuts inside a curved path.
        double speed=(route.position(t+.005)-route.position(t-.005)).length()/.01;
        worst=std::max(worst,std::abs(speed/light::c-1.));
        assert(std::abs(speed/light::c-1.)<.00001);
        Camera camera=light::flight(double(t)/light::seconds);
        assert(camera.front.x==1. && camera.front.y==0. && camera.front.z==0.);
        assert((camera.right-lastCamera.right).length()==0. && (camera.up-lastCamera.up).length()==0.);
        assert(camera.lens==lastCamera.lens);
        V velocity=route.position(t+.005)-route.position(t-.005);
        assert(velocity.x<0. && std::hypot(velocity.y,velocity.z)/(-velocity.x)<.02);
        lastCamera=camera;
    }
    // Prove clearance along the continuous curve, not only one-second frames.
    for(int body=0;body<sol::count;body++){
        double closest=1e100;size_t sample=0;
        for(size_t i=0;i<route.samples.size();i++){
            double distance=(route.curve(route.samples[i].u)-light::center(body)).length();
            if(distance<closest){closest=distance;sample=i;}
        }
        double lo=route.samples[sample>1?sample-2:0].u;
        double hi=route.samples[std::min(sample+2,route.samples.size()-1)].u;
        for(int k=0;k<60;k++){
            double a=lo+(hi-lo)/3.,b=hi-(hi-lo)/3.;
            if((route.curve(a)-light::center(body)).length()<(route.curve(b)-light::center(body)).length())hi=b;
            else lo=a;
        }
        double clearance=(route.curve((lo+hi)*.5)-light::center(body)).length();
        if(clearance<=sol::clearance(body)*1.1)std::cerr<<"Clearance failed for "<<sol::worlds[body].name<<": "<<clearance<<" km\n";
        assert(clearance>sol::clearance(body)*1.1);
    }
    for(int i=0;i<light::count;i++){
        double time=route.encounters[i];
        assert(light::adjacent(light::previewTime(i),1)==std::min(i+1,light::count-1));
        assert(light::adjacent(light::previewTime(i),-1)==std::max(i-1,0));
        if(i){
            int body=light::bodies[i];
            assert(std::abs(route.position(time).x+sol::worlds[body].orbit)<.02);
            assert(std::abs((route.position(time)-light::center(body)).length()-route.clearance(body))<.02);
        }
        if(i)assert(time>route.encounters[i-1]);
        Camera encounter=light::flight(light::previewTime(i)/light::seconds);
        V target=light::center(light::bodies[i])-encounter.pos;
        assert(target.dot(encounter.front)>0.);
        assert(std::abs(target.dot(encounter.up))/target.dot(encounter.front)<encounter.lens);
        Camera previous=light::flight(std::max(0.,time-60.)/light::seconds);
        for(int frame=1;frame<=7200;frame++){
            double t=std::clamp(time-60.+frame/60.,0.,light::seconds);
            Camera camera=light::flight(t/light::seconds);
            assert(camera.front.dot(previous.front)>.9999 && camera.right.dot(previous.right)>.9999);
            assert(std::abs(camera.front.length()-1.)<1e-10 && std::abs(camera.up.length()-1.)<1e-10);
            assert(std::abs(camera.front.dot(camera.up))<1e-10 && std::isfinite(camera.lens) && camera.lens>0.);
            previous=camera;
        }
        std::cout<<sol::worlds[light::bodies[i]].name<<' '<<std::fixed<<std::setprecision(6)<<time
                 <<" s phase "<<time/light::seconds<<'\n';
    }
    // Large wall-clock gaps must not inherit the 75 ms free-flight cap.
    assert(std::abs(light::advance(0.,3600.,1.)-1./6.)<1e-12);
    double phase=0.;for(int i=0;i<21600;i++)phase=light::advance(phase,1.,1.);
    assert(std::abs(phase-1.)<1e-10);
    assert(light::advance(.9,3600.,1.)==1.);
    std::cout<<"Light-speed checks passed. Route "<<route.length<<" km; duration "<<light::seconds
             <<" s; worst sampled speed error "<<std::scientific<<worst<<".\n";
}
