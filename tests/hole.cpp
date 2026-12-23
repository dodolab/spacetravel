#include "../renderer.h"
#include <cassert>

// Exercise the real GPU at a fixed camera pose, so camera motion cannot make a
// stationary disk or particle field pass the animation checks.
int main(int argc,char** argv){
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
        std::vector<float> p(r.w*r.h*4);
        glReadPixels(0,0,r.w,r.h,GL_RGBA,GL_FLOAT,p.data());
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
    // Validate propagated ray footprints against neighboring traced hit radii.
    // The local path attachment stores radius and its two pixel derivatives.
    gas(43.2);glReadBuffer(GL_COLOR_ATTACHMENT1);auto hitInfo=pixels();glReadBuffer(GL_COLOR_ATTACHMENT0);
    double footprintError=0.;int footprintChecks=0;
    for(int y=1;y<h-1;y++)for(int x=1;x<w-1;x++){
        int k=4*(y*w+x);double radius=hitInfo[k+1];
        double left=hitInfo[k-4+1],right=hitInfo[k+4+1];
        double down=hitInfo[k-4*w+1],up=hitInfo[k+4*w+1];
        if(std::min({radius,left,right,down,up})<3.6 || std::max({radius,left,right,down,up})>16.)continue;
        double dx=(right-left)*.5,dy=(up-down)*.5,norm=std::hypot(dx,dy);
        if(norm<.02 || norm>.25 || std::abs(right+left-2.*radius)>.02 || std::abs(up+down-2.*radius)>.02)continue;
        footprintError+=std::hypot(hitInfo[k+2]-dx,hitInfo[k+3]-dy)/(.005+norm);footprintChecks++;
    }
    std::cout<<"Ray footprint error "<<footprintError/std::max(1,footprintChecks)<<" over "<<footprintChecks<<" samples\n";
    assert(footprintChecks>100 && footprintError/footprintChecks<.2);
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
        "if(probeRate!=0){float r=probeRate==2?mix(3.,18.,gl_FragCoord.x/frame.x):probeRadius;"
        "color=vec4(diskRotationRate(r),0.,0.,1.);return;}"
        "float a=gl_FragCoord.y/frame.y*2.*PI;"
        "color=vec4(disk(vec3(cos(a),0.,sin(a)),probeRadius,0.,1.,0.,vec3(0.),vec3(0.)).rgb,1.);}");
    r.LinkProgram(probe);
    GLint linked=0;r.GetProgramiv(probe,GL_LINK_STATUS,&linked);assert(linked);
    r.DrawBuffers(1,&output);
    auto material=[&](double radius,double time){
        r.use(probe);uniforms(time);r.set("probeRadius",radius);r.triangle();return pixels();
    };
    auto inner=material(4.,43.2),outer=material(12.,43.2);
    double innerMotion=difference(inner,material(4.,43.4))/signal(inner);
    double outerMotion=difference(outer,material(12.,43.4))/signal(outer);
    std::cout<<"Relative material change (inner / outer): "<<innerMotion<<" / "<<outerMotion<<std::endl;
    // The outer material also advects now: it must remain visibly slower than
    // the inner flow, rather than forming an almost stationary second zone.
    assert(innerMotion>3.*outerMotion && outerMotion<.2);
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
    assert(rateAt(12.)<.05 && rateAt(4.)>8.*rateAt(8.));
    // Scan the full emitting radius, including the former 3.5/6.5 Rs joins.
    // A speed drop concentrated in a narrow annulus must fail even if the
    // individual rate function is technically continuous at its endpoints.
    r.set("probeRate",2);r.triangle();auto profile=pixels();
    for(int x=1;x<w;x++)assert(profile[4*x]<profile[4*(x-1)]);
    double minShear=1e9,maxShear=0.;
    for(int x=2;x<w-2;x++){
        double radiusA=3.+15.*(x-1.5)/w,radiusB=3.+15.*(x+2.5)/w;
        double shear=-log(double(profile[4*(x+2)])/profile[4*(x-2)])/log(radiusB/radiusA);
        minShear=std::min(minShear,shear);maxShear=std::max(maxShear,shear);
    }
    assert(minShear>2. && maxShear<5. && maxShear-minShear<.5);
    // Measure visible motion after bloom and tone mapping, at a frozen camera.
    // Raw HDR differences alone can pass while a magnified white disk looks still.
    r.resize(960,540);
    Settings settings;
    auto photograph=[&](Camera camera,double time,double detail=1.,double lod=1.,int samples=4){
        r.use(r.scene);r.set("flowDetail",detail);r.set("diskLod",lod);
        r.begin();
        for(int i=0;i<samples;i++)r.sample(3,camera,time,i,1./samples,settings);
        r.finish(0.,0,0,1.);
        return pixels();
    };
    ULONG_PTR gdiplusToken=0;
    Gdiplus::GdiplusStartupInput gdiplusInput;
    if(argc>1)Gdiplus::GdiplusStartup(&gdiplusToken,&gdiplusInput,nullptr);
    struct Motion { double pixels,blocks,white;int lit; };
    auto visibleMotion=[&](const std::vector<float>& first,const std::vector<float>& second){
        double change=0.;int lit=0,white=0;
        for(size_t k=0;k<first.size();k+=4){
            double luma=(first[k]+first[k+1]+first[k+2])/3.;
            if(luma<.25)continue;
            lit++;if(luma>.9)white++;
            change+=(std::abs(first[k]-second[k])+std::abs(first[k+1]-second[k+1])+std::abs(first[k+2]-second[k+2]))/3.;
        }
        // Average 8x8 tiles before comparison: readable moving structures must
        // survive removal of fine shimmer and subpixel noise.
        double blocks=0.;int tiles=0;
        for(int y=0;y<r.h;y+=8)for(int x=0;x<r.w;x+=8){
            double a=0.,b=0.;int n=0;
            for(int dy=0;dy<8 && y+dy<r.h;dy++)for(int dx=0;dx<8 && x+dx<r.w;dx++){
                int k=4*((y+dy)*r.w+x+dx);
                for(int c=0;c<3;c++){a+=first[k+c];b+=second[k+c];n++;}
            }
            if(a/n>.25){blocks+=std::abs(a-b)/n;tiles++;}
        }
        return Motion{change/std::max(1,lit),blocks/std::max(1,tiles),double(white)/std::max(1,lit),lit};
    };
    for(int view=0;view<5;view++){
        double phase=view==0?0.:view==2?.75:.25;
        Camera camera=flight(3,phase);
        if(view==3)camera.lens*=.65; // optical zoom, unchanged position and clock
        if(view==4)camera.pos=camera.pos*.85; // manual approach
        for(double time:{1.,60.,180.,600.,1.e8}){
            auto baseFirst=photograph(camera,time,0.),baseSecond=photograph(camera,time+1./30.,0.);
            auto baseline=visibleMotion(baseFirst,baseSecond);
            auto first=photograph(camera,time),second=photograph(camera,time+1./30.);
            auto motion=visibleMotion(first,second);
            if(argc>1)std::cout<<"View "<<view<<" time "<<time<<" motion "<<motion.pixels<<" / coarse "<<motion.blocks
                              <<" (baseline "<<baseline.pixels<<" / "<<baseline.blocks<<") white "<<motion.white<<std::endl;
            assert(motion.lit>1000);
            if(view==0)assert(difference(first,baseFirst)==0.);
            if(view==1 || view>=3){
                assert(motion.pixels>baseline.pixels*1.5);
                assert(motion.blocks>baseline.blocks*1.5);
                assert(motion.white<.4);
            }
            if(view==2)assert(motion.pixels>=baseline.pixels);
            if(argc>1 && time==60.)r.save(fs::path("validation/cinematic")/(string(argv[1])+"-view"+std::to_string(view)+".png"));
        }
    }
    // Compare single live samples with a 4x supersampled reference while zooming.
    // Exclude silhouettes so this measures texture aliasing rather than coverage.
    settings.quality=2;
    constexpr int aaWidth=320,aaHeight=180,scale=4;
    for(double phase:{.25,.75})for(double zoom:{.65,1.,1.3}){
        Camera camera=flight(3,phase);camera.lens*=zoom;
        r.resize(aaWidth,aaHeight);
        auto filtered=photograph(camera,60.,1.,1.,1);
        auto unfiltered=photograph(camera,60.,1.,0.,1);
        r.resize(aaWidth*scale,aaHeight*scale);
        auto high=photograph(camera,60.,1.,1.,8);
        std::vector<float> reference(aaWidth*aaHeight*4);
        for(int y=0;y<aaHeight;y++)for(int x=0;x<aaWidth;x++)for(int c=0;c<3;c++){
            double sum=0.;
            for(int dy=0;dy<scale;dy++)for(int dx=0;dx<scale;dx++)
                sum+=high[4*((y*scale+dy)*aaWidth*scale+x*scale+dx)+c];
            reference[4*(y*aaWidth+x)+c]=float(sum/(scale*scale));
        }
        auto luma=[&](int k){return (reference[k]+reference[k+1]+reference[k+2])/3.;};
        double filteredError=0.,unfilteredError=0.;int count=0;
        for(int y=1;y<aaHeight-1;y++)for(int x=1;x<aaWidth-1;x++){
            int k=4*(y*aaWidth+x);double value=luma(k);
            if(value<.25 || value>.92)continue;
            if(std::max({std::abs(luma(k-4)-value),std::abs(luma(k+4)-value),
                         std::abs(luma(k-4*aaWidth)-value),std::abs(luma(k+4*aaWidth)-value)})>.12)continue;
            for(int c=0;c<3;c++){
                filteredError+=std::abs(filtered[k+c]-reference[k+c]);
                unfilteredError+=std::abs(unfiltered[k+c]-reference[k+c]);
            }
            count++;
        }
        std::cout<<"LOD reference error phase "<<phase<<" zoom "<<zoom<<": "
                 <<filteredError/(3*count)<<" vs "<<unfilteredError/(3*count)<<" over "<<count<<" pixels\n";
        assert(count>1000);
        assert(filteredError<unfilteredError*.8);
    }
    if(gdiplusToken)Gdiplus::GdiplusShutdown(gdiplusToken);
    std::cout<<"Black-hole GPU checks passed: flowing gas, sparse moving debris, "
               "occlusion, volumetric clouds, continuous radial shear, readable zoomed flow, filtered LOD, repeatability "
               "and long-session motion.\n";
    wglMakeCurrent(nullptr,nullptr);wglDeleteContext(context);
    ReleaseDC(hwnd,dc);DestroyWindow(hwnd);
}
