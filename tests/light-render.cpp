#include "../renderer.h"
#include <cassert>
#include <iostream>

int main(int argc,char** argv){
    WNDCLASSA wc{};wc.lpfnWndProc=DefWindowProcA;wc.hInstance=GetModuleHandle(nullptr);
    wc.lpszClassName="VoyageLightCheck";wc.style=CS_OWNDC;RegisterClassA(&wc);
    HWND hwnd=CreateWindowA(wc.lpszClassName,"",WS_POPUP,0,0,64,64,0,0,wc.hInstance,0);
    HDC dc=GetDC(hwnd);PIXELFORMATDESCRIPTOR pf{};pf.nSize=sizeof pf;pf.nVersion=1;
    pf.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL;pf.iPixelType=PFD_TYPE_RGBA;pf.cColorBits=32;
    assert(SetPixelFormat(dc,ChoosePixelFormat(dc,&pf),&pf));
    HGLRC context=wglCreateContext(dc);assert(wglMakeCurrent(dc,context));
    ULONG_PTR token=0;Gdiplus::GdiplusStartupInput input;
    assert(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok);
    Renderer renderer(31);renderer.resize(480,270);Settings settings;
    auto render=[&](Camera camera,double time,int scene=light::scene){
        renderer.begin();
        for(int i=0;i<4;i++)renderer.sample(scene,camera,time,i,.25,settings);
        renderer.finish(0.);
        std::vector<float> pixels(480*270*4);
        glReadPixels(0,0,480,270,GL_RGBA,GL_FLOAT,pixels.data());
        for(float value:pixels)assert(std::isfinite(value));
        assert(glGetError()==GL_NO_ERROR);return pixels;
    };
    auto getInt=load<PFNGLGETUNIFORMIVPROC>("glGetUniformiv");
    auto getFloat=load<PFNGLGETUNIFORMFVPROC>("glGetUniformfv");
    auto contains=[&](int body){
        GLint n=0;getInt(renderer.systemProgram,renderer.GetUniformLocation(renderer.systemProgram,"worldCount"),&n);
        for(int k=0;k<n;k++){
            float material[3];string name="materials["+std::to_string(k)+"]";
            getFloat(renderer.systemProgram,renderer.GetUniformLocation(renderer.systemProgram,name.c_str()),material);
            if(int(material[0])==body)return true;
        }
        return false;
    };
    for(int i=0;i<light::count;i++){
        double time=light::previewTime(i);
        auto pixels=render(light::flight(time/light::seconds),time);
        if(i)assert(contains(light::bodies[i]));
    }
    double time=light::route().encounters[3];Camera earth=sol::flight(sol::Earth,.34);
    earth.pos=earth.pos-sol::center(sol::Earth)+light::center(sol::Earth);
    renderer.orbitOpacity=0.;
    auto first=render(earth,time),second=render(earth,time+60.);
    double change=0.,signal=0.;
    for(size_t k=0;k<first.size();k++)if(k%4!=3){change+=std::abs(first[k]-second[k]);signal+=first[k];}
    assert(change>1. && change/signal<.08);
    auto orbitSignal=[&](double time,bool flat=false){
        Camera camera=light::flight(time/light::seconds);
        if(flat)camera.pos.y=0.;
        renderer.orbitOpacity=0.;auto clean=render(camera,time);
        renderer.orbitOpacity=1.;auto guides=render(camera,time);
        for(size_t k=0;k<guides.size();k++)guides[k]-=clean[k];
        return guides;
    };
    // Outside the local Mercury flyby, the former exactly coplanar coast made
    // all distant guides project onto stationary lines through the Sun.
    auto early=orbitSignal(80.),late=orbitSignal(140.);
    auto flatEarly=orbitSignal(80.,true),flatLate=orbitSignal(140.,true);
    double movement=0.,energy=0.;
    double flatMovement=0.,flatEnergy=0.;
    for(size_t k=0;k<early.size();k++)if(k%4!=3){
        movement+=std::abs(early[k]-late[k]);energy+=std::abs(early[k]);
        flatMovement+=std::abs(flatEarly[k]-flatLate[k]);flatEnergy+=std::abs(flatEarly[k]);
    }
    std::cout<<"Coast orbit movement: "<<movement/energy<<"; coplanar reference "<<flatMovement/flatEnergy<<'\n'<<std::flush;
    assert(energy>10. && movement/energy>.1 && movement/energy>1.5*flatMovement/flatEnergy);
    for(int body:{sol::Jupiter,sol::Saturn}){
        auto orbit=orbits::circle(body==sol::Jupiter?sol::Io:sol::Titan,false);
        V normal=orbit.u.cross(orbit.v);
        Camera camera(orbit.origin+(normal*1.4+orbit.u*.3)*sol::worlds[body==sol::Jupiter?sol::Callisto:sol::Titan].orbit,
                      orbit.origin,0.,65.);
        renderer.orbitOpacity=0.;auto clean=render(camera,0.,countScenes+body);
        renderer.orbitOpacity=1.;auto guides=render(camera,0.,countScenes+body);
        int changed=0;
        for(size_t k=0;k<clean.size();k+=4)
            if(std::abs(clean[k]-guides[k])+std::abs(clean[k+1]-guides[k+1])+std::abs(clean[k+2]-guides[k+2])>.02)changed++;
        assert(changed>500);
        if(argc>1){
            renderer.resize(1280,720);renderer.begin();
            for(int sample=0;sample<16;sample++)renderer.sample(countScenes+body,camera,0.,sample,1./16.,settings);
            renderer.finish(0.);
            renderer.save(fs::path(argv[1])/(string(sol::worlds[body].name)+"-orbits.png"));
            renderer.resize(480,270);
        }
    }
    // Isolate the actual line shader: the Sun hides a guide behind its disk,
    // while the same guide in front remains visible.
    Camera solar({-1391400,0,0},{0,0,0},0.,58.);
    auto linePixel=[&](double depth){
        renderer.BindFramebuffer(GL_FRAMEBUFFER,renderer.targets[2]);
        glViewport(0,0,480,270);
        glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
        renderer.use(renderer.orbitProgram);renderer.systemUniforms(solar,true);
        renderer.set("forwardDir",solar.front);renderer.set("rightDir",solar.right);renderer.set("upDir",solar.up);
        renderer.set("frame",V{480,270,solar.lens});
        glBegin(GL_QUADS);glColor4f(1,1,1,1);glTexCoord2d(0,depth);
        glVertex4f(-1,-1,0,1);glVertex4f(1,-1,0,1);glVertex4f(1,1,0,1);glVertex4f(-1,1,0,1);glEnd();
        float pixel[4];glReadPixels(240,135,1,1,GL_RGBA,GL_FLOAT,pixel);return pixel[0];
    };
    assert(linePixel(2000000.)==0.);
    assert(linePixel(100000.)>.9);
    if(argc>1){
        renderer.resize(1280,720);
        const double offsets[]={-100.,-60.,-10.,-.1,.03,.08,1.,10.,60.};
        for(int i=0;i<9;i++){
            double time=light::route().encounters[1]+offsets[i];
            renderer.begin();
            for(int sample=0;sample<8;sample++)renderer.sample(light::scene,light::flight(time/light::seconds),time,sample,1./8.,settings);
            renderer.finish(0.);
            renderer.save(fs::path(argv[1])/("Mercury-"+std::to_string(i)+".png"));
        }
    }
    std::cout<<"Light-speed GPU checks passed: ten flybys, planetary rotation, Jupiter/Saturn guides and front/back occlusion.\n";
    Gdiplus::GdiplusShutdown(token);wglMakeCurrent(nullptr,nullptr);wglDeleteContext(context);
    ReleaseDC(hwnd,dc);DestroyWindow(hwnd);
}
