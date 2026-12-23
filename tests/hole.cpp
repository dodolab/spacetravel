#include "../renderer.h"
#include <cassert>

// Exercise the real GPU at a fixed camera pose, so camera motion cannot make a
// stationary disk or particle field pass the animation checks.
int main(){
    WNDCLASSA wc{};
    wc.lpfnWndProc=DefWindowProcA;wc.hInstance=GetModuleHandle(nullptr);
    wc.lpszClassName="VoyageHoleCheck";wc.style=CS_OWNDC;
    RegisterClassA(&wc);
    HWND hwnd=CreateWindowA(wc.lpszClassName,"",WS_POPUP,0,0,64,64,0,0,wc.hInstance,0);
    HDC dc=GetDC(hwnd);
    PIXELFORMATDESCRIPTOR pf{};pf.nSize=sizeof pf;pf.nVersion=1;
    pf.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL;pf.iPixelType=PFD_TYPE_RGBA;pf.cColorBits=32;
    assert(SetPixelFormat(dc,ChoosePixelFormat(dc,&pf),&pf));
    HGLRC context=wglCreateContext(dc);assert(wglMakeCurrent(dc,context));
    Renderer r(31);
    constexpr int dustCount=Renderer::dustCount,rockCount=Renderer::rockCount;
    constexpr int w=480,h=270;
    r.resize(w,h);glViewport(0,0,w,h);
    Camera cam=flight(3,.18);
    auto uniforms=[&](double time){
        r.set("eye",cam.pos);r.set("forwardDir",cam.front);
        r.set("rightDir",cam.right);r.set("upDir",cam.up);
        r.set("frame",V{w,h,cam.lens});r.set("seed",31);
        r.set("scene",3);r.set("quality",1);r.set("iteration",0);
        r.set("dustCount",dustCount);r.set("cloudAmount",0.);
        r.Uniform1d(r.GetUniformLocation(r.current,"holeTime"),time);
    };
    auto pixels=[&](){
        std::vector<float> p(w*h*4);
        glReadPixels(0,0,w,h,GL_RGBA,GL_FLOAT,p.data());
        for(float x:p)assert(std::isfinite(x));
        assert(glGetError()==GL_NO_ERROR);
        return p;
    };
    auto signal=[](const std::vector<float>& p){
        double sum=0.;
        for(size_t i=0;i<p.size();i++)if(i%4!=3)sum+=std::abs(p[i]);
        return sum;
    };
    auto difference=[](const std::vector<float>& a,const std::vector<float>& b){
        double sum=0.;
        for(size_t i=0;i<a.size();i++)if(i%4!=3)sum+=std::abs(a[i]-b[i]);
        return sum;
    };
    std::vector<float> depth(w*h*4,60000.f);
    r.BindFramebuffer(GL_FRAMEBUFFER,r.targets[0]);
    GLenum output=GL_COLOR_ATTACHMENT0;
    r.DrawBuffers(1,&output);
    r.FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,0,0);
    r.FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT2,GL_TEXTURE_2D,0,0);
    auto particles=[&](double time,int first,int count){
        r.ActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,r.tex[1]);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w,h,GL_RGBA,GL_FLOAT,depth.data());
        glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        r.use(r.debris);uniforms(time);glDrawArrays(GL_POINTS,first,count);
        glDisable(GL_BLEND);
        return pixels();
    };
    auto dust=particles(43.2,0,dustCount),rocks=particles(43.2,dustCount,rockCount);
    assert(signal(dust)>1. && signal(rocks)>.01);
    assert(difference(dust,particles(43.2,0,dustCount))==0.);
    assert(difference(dust,particles(45.2,0,dustCount))>.01);
    assert(difference(rocks,particles(45.2,dustCount,rockCount))>.001);
    assert(difference(particles(1.e8,0,dustCount+rockCount),particles(1.e8+.25,0,dustCount+rockCount))>.001);
    // Occluders must clip each fragment of a sprite, including straddling ones.
    for(int y=0;y<h;y++)for(int x=0;x<w/2;x++)depth[4*(y*w+x)]=0.f;
    auto clipped=particles(43.2,0,dustCount+rockCount);
    for(int y=0;y<h;y++)for(int x=0;x<w/2-1;x++)for(int k=0;k<3;k++)
        assert(clipped[4*(y*w+x)+k]==0.f);
    assert(signal(clipped)>.01 && signal(clipped)<signal(dust)+signal(rocks));
    std::fill(depth.begin(),depth.end(),0.f);
    assert(signal(particles(43.2,0,dustCount+rockCount))==0.);

    r.FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,r.tex[1],0);
    GLenum outputs[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};
    r.DrawBuffers(2,outputs);
    auto gas=[&](double time,double cloudAmount=0.){
        r.use(r.scene);uniforms(time);r.set("cloudAmount",cloudAmount);r.triangle();return pixels();
    };
    auto a=gas(43.2),b=gas(43.35);
    assert(signal(a)>100. && difference(a,b)>100.);
    assert(difference(a,gas(43.2))==0.);
    assert(difference(gas(1.e8),gas(1.e8+1./60.))>1.);
    // At a wide pose the cloud layer must add finite, repeatable structure.
    cam=flight(3,0.);
    auto clear=gas(43.2),cloudy=gas(43.2,1.);
    assert(difference(clear,cloudy)>10.);
    assert(difference(cloudy,gas(43.2,1.))==0.);
    // Include a tangent view, a camera inside the clouds, and long clocks.
    for(double phase:{.12,.25,.5,.75,.9}){
        cam=flight(3,phase);gas(1.e8,1.);
    }
    // Sample the actual disk material at a fixed radius and all azimuths. This
    // separates its radial motion profile from lensing, brightness and camera.
    GLuint probe=r.CreateProgram();
    auto compile=[&](GLenum stage,const string& source){
        GLuint shader=r.CreateShader(stage);
        const char* text=source.c_str();
        r.ShaderSource(shader,1,&text,nullptr);r.CompileShader(shader);
        GLint ok=0;r.GetShaderiv(shader,GL_COMPILE_STATUS,&ok);assert(ok);
        r.AttachShader(probe,shader);r.DeleteShader(shader);
    };
    compile(GL_VERTEX_SHADER,"#version 450 compatibility\nvoid main(){"
        "vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(p*2.-1.,0.,1.);}");
    compile(GL_FRAGMENT_SHADER,"#version 450 compatibility\n"+GL::read("common.glsl")+
        GL::read("sky.glsl")+GL::read("lens.glsl")+
        "\nuniform float probeRadius;uniform int probeRate;layout(location=0) out vec4 color;void main(){"
        "if(probeRate!=0){color=vec4(diskRotationRate(probeRadius),0.,0.,1.);return;}"
        "float a=gl_FragCoord.y/frame.y*2.*PI;"
        "color=vec4(disk(vec3(cos(a),0.,sin(a)),probeRadius,0.,1.,0.).rgb,1.);}");
    r.LinkProgram(probe);
    GLint linked=0;r.GetProgramiv(probe,GL_LINK_STATUS,&linked);assert(linked);
    r.DrawBuffers(1,&output);
    auto material=[&](double radius,double time){
        r.use(probe);uniforms(time);r.set("probeRadius",radius);r.triangle();return pixels();
    };
    auto inner=material(4.,43.2),outer=material(12.,43.2);
    double innerMotion=difference(inner,material(4.,43.4))/signal(inner);
    double outerMotion=difference(outer,material(12.,43.4))/signal(outer);
    assert(innerMotion>3.*outerMotion && outerMotion<.1);
    // Visible rotation of the whole inner gas must be rapid, rather than only
    // high-frequency turbulence. The inner 3.5-4 Rs complete a lap in 1-2 s.
    auto rateAt=[&](double radius){
        r.use(probe);uniforms(0.);r.set("probeRadius",radius);r.set("probeRate",1);
        r.triangle();auto p=pixels();return double(p[0]);
    };
    for(double radius:{3.5,4.}){
        double seconds=6.283185307179586/rateAt(radius);
        assert(seconds>1. && seconds<2.);
    }
    assert(rateAt(12.)<.01 && rateAt(4.)>100.*rateAt(8.));
    std::cout<<"Black-hole GPU checks passed: flowing gas, sparse moving debris, "
               "occlusion, volumetric clouds, rapid inner orbit, slow outer disk, repeatability "
               "and long-session motion.\n";
    wglMakeCurrent(nullptr,nullptr);wglDeleteContext(context);
    ReleaseDC(hwnd,dc);DestroyWindow(hwnd);
}
