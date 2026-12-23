#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <shlwapi.h>
#include <gdiplus.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <vector>
#include <string>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <stdexcept>
#include "light.h"
#include "orbits.h"

namespace fs=std::filesystem;
using std::string;
using std::runtime_error;

template<class F> F load(const char* name) {
    auto ptr=wglGetProcAddress(name);
    if(!ptr) throw runtime_error(string("OpenGL 4.5 compatibility driver required: ")+name);
    return reinterpret_cast<F>(ptr);
}
struct GL {
#define ENTRY(type,name) PFNGL##type##PROC name=load<PFNGL##type##PROC>("gl"#name)
    ENTRY(CREATESHADER,CreateShader);
    ENTRY(SHADERSOURCE,ShaderSource);
    ENTRY(COMPILESHADER,CompileShader);
    ENTRY(GETSHADERIV,GetShaderiv);
    ENTRY(GETSHADERINFOLOG,GetShaderInfoLog);
    ENTRY(DELETESHADER,DeleteShader);
    ENTRY(CREATEPROGRAM,CreateProgram);
    ENTRY(ATTACHSHADER,AttachShader);
    ENTRY(LINKPROGRAM,LinkProgram);
    ENTRY(GETPROGRAMIV,GetProgramiv);
    ENTRY(GETPROGRAMINFOLOG,GetProgramInfoLog);
    ENTRY(USEPROGRAM,UseProgram);
    ENTRY(UNIFORM1I,Uniform1i);
    ENTRY(UNIFORM1F,Uniform1f);
    ENTRY(UNIFORM1D,Uniform1d);
    ENTRY(UNIFORM3F,Uniform3f);
    ENTRY(GETUNIFORMLOCATION,GetUniformLocation);
    ENTRY(GENFRAMEBUFFERS,GenFramebuffers);
    ENTRY(BINDFRAMEBUFFER,BindFramebuffer);
    ENTRY(FRAMEBUFFERTEXTURE2D,FramebufferTexture2D);
    ENTRY(CHECKFRAMEBUFFERSTATUS,CheckFramebufferStatus);
    ENTRY(DRAWBUFFERS,DrawBuffers);
    ENTRY(ACTIVETEXTURE,ActiveTexture);
    ENTRY(TEXSTORAGE3D,TexStorage3D);
    ENTRY(BINDIMAGETEXTURE,BindImageTexture);
    ENTRY(DISPATCHCOMPUTE,DispatchCompute);
    ENTRY(MEMORYBARRIER,MemoryBarrier);
    ENTRY(GENERATEMIPMAP,GenerateMipmap);
#undef ENTRY
    GLuint current=0;
    void use(GLuint p){UseProgram(current=p);}
    void set(const char* key,int v){Uniform1i(GetUniformLocation(current,key),v);}
    void set(const char* key,double v){Uniform1f(GetUniformLocation(current,key),float(v));}
    void set(const char* key,V v){Uniform3f(GetUniformLocation(current,key),v.x,v.y,v.z);}
    static string read(string file){
#ifdef VOYAGE_GUI
        std::replace(file.begin(),file.end(),'.','_');
        HRSRC resource=FindResourceA(nullptr,file.c_str(),RT_RCDATA);
        HGLOBAL data=resource?LoadResource(nullptr,resource):nullptr;
        if(!data)throw runtime_error("Missing embedded resource: "+file);
        return string(static_cast<const char*>(LockResource(data)),SizeofResource(nullptr,resource));
#else
        string path=(file.ends_with(".jpg")?"maps/":"shaders/")+file;
        std::ifstream f(path,std::ios::binary);
        if(!f) throw runtime_error("Cannot open "+path);
        return string(std::istreambuf_iterator<char>(f),{});
#endif
    }
    GLuint program(string frag,string vert="screen.vert"){
        GLuint p=CreateProgram();
        char log[16384]={};
        GLint ok;
        auto add=[&](GLenum stage,const string& file){
            string src="#version 450 compatibility\n";
            if(file=="scene.frag" || file=="system.frag" || file=="stars.vert" ||
               file=="debris.vert" || file=="debris.frag")src+=read("common.glsl")+"\n";
            if(file=="system.frag")src+=read("sky.glsl")+"\n"+read("solar.glsl")+"\n";
            if(file=="scene.frag") for(auto path:{"sky.glsl","solar.glsl","volume.glsl","lens.glsl"})
                src+=read(path)+"\n";
            src+=read(file);
            const char* data=src.c_str();
            auto s=CreateShader(stage);
            ShaderSource(s,1,&data,nullptr);
            CompileShader(s);
            GetShaderiv(s,GL_COMPILE_STATUS,&ok);
            if(!ok){GetShaderInfoLog(s,sizeof log,nullptr,log);throw runtime_error(file+": "+log);}
            AttachShader(p,s); DeleteShader(s);
        };
        if(frag.ends_with(".comp")) add(GL_COMPUTE_SHADER,frag);
        else {add(GL_VERTEX_SHADER,vert);add(GL_FRAGMENT_SHADER,frag);}
        LinkProgram(p);
        GetProgramiv(p,GL_LINK_STATUS,&ok);
        if(!ok){GetProgramInfoLog(p,sizeof log,nullptr,log);throw runtime_error(frag+": "+log);}
        return p;
    }
};

struct Settings {
    int quality=1,seed=31,morph=0,stellar=0;
    double ev=0;
};
struct Renderer: GL {
    static constexpr int dustCount=256,rockCount=24;
    GLuint scene=program("scene.frag"),stars=program("stars.frag","stars.vert"),
        debris=program("debris.frag","debris.vert"),
        sum=program("sum.frag"),post=program("post.frag");
    // Texture units 1..5: scene color, local extinction, sum, PNG, disk extinction.
    GLuint tex[5],targets[3];
    GLuint systemProgram=0,orbitProgram=0,maps[sol::count]={};
    double orbitOpacity=1.;
    static void coverageMask(BYTE* pixels,int width,int height){
        // Partial flyby mosaics use black for unmapped terrain. Feather
        // inwards in map space, before generating mip levels. Reject isolated
        // dark pixels so genuine shadows are not mistaken for the mask.
        auto alpha=[&](int x,int y)->BYTE&{return pixels[4*(x+y*width)+3];};
        auto dark=[&](int x,int y){
            auto p=pixels+4*(x+y*width);
            return std::max({p[0],p[1],p[2]})<=6;
        };
        int step=std::max(1,3200/width);
        for(int y=0;y<height;y++)for(int x=0;x<width;x++){
            int a=dark(x,y)&&dark(std::max(0,x-2),y)&&dark(std::min(width-1,x+2),y)?0:255;
            if(x)a=std::min(a,alpha(x-1,y)+step);
            if(y)a=std::min(a,alpha(x,y-1)+step);
            alpha(x,y)=BYTE(a);
        }
        for(int y=height-1;y>=0;y--)for(int x=width-1;x>=0;x--){
            int a=alpha(x,y);
            if(x+1<width)a=std::min(a,alpha(x+1,y)+step);
            if(y+1<height)a=std::min(a,alpha(x,y+1)+step);
            alpha(x,y)=BYTE(a);
        }
    }
    GLuint loadMap(string name){
        string bytes=read(name+".jpg");
        auto stream=SHCreateMemStream(reinterpret_cast<const BYTE*>(bytes.data()),UINT(bytes.size()));
        if(!stream)throw runtime_error("Cannot open map "+name);
        GLuint texture=0;
        {
            Gdiplus::Bitmap bitmap(stream);
            int x=bitmap.GetWidth(),y=bitmap.GetHeight();
            Gdiplus::Rect rect(0,0,x,y);
            Gdiplus::BitmapData data{};
            if(x&&y&&bitmap.LockBits(&rect,Gdiplus::ImageLockModeRead|Gdiplus::ImageLockModeWrite,PixelFormat32bppARGB,&data)==Gdiplus::Ok){
                if(name=="pluto"||name=="ura5vuu2"||name=="nep1vuu2")
                    coverageMask(static_cast<BYTE*>(data.Scan0),x,y);
                glGenTextures(1,&texture);
                glBindTexture(GL_TEXTURE_2D,texture);
                glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,x,y,0,GL_BGRA,GL_UNSIGNED_BYTE,data.Scan0);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
                GenerateMipmap(GL_TEXTURE_2D);
                bitmap.UnlockBits(&data);
            }
        }
        stream->Release();
        if(!texture)throw runtime_error("Cannot decode map "+name);
        return texture;
    }
    void prepareSystem(){
        // One load when the route is first selected; avoid blocking a moving
        // camera for JPEG decode, mask reconstruction or mip generation.
        systemProgram=program("system.frag");
        orbitProgram=program("orbits.frag","orbits.vert");
        ActiveTexture(GL_TEXTURE6);
        for(int i=1;i<sol::count;i++){
            const char* name=sol::worlds[i].map;
            if(*name)maps[i]=loadMap(name);
        }
        ActiveTexture(GL_TEXTURE14);loadMap("earth_clouds");
        ActiveTexture(GL_TEXTURE15);loadMap("earth_nightmap");
    }
    void systemUniforms(const Camera& cam,bool physical=false){
        // Keep only resolved worlds; send the nearest surfaces last so the
        // fragment shader can composite transparent rings and haze in order.
        struct Visible { int id; double distance; };
        std::vector<Visible> visible;
        for(int i=1;i<sol::count;i++){
            V delta=(physical?light::center(i):sol::center(i))-cam.pos;
            double distance=delta.length();
            if(physical){
                double bound=sol::worlds[i].radius*2.7,z=delta.dot(cam.front),aspect=double(w)/h;
                double horizontal=cam.lens*aspect;
                if(z<-bound || std::abs(delta.dot(cam.right))>z*horizontal+bound*sqrt(1.+horizontal*horizontal) ||
                   std::abs(delta.dot(cam.up))>z*cam.lens+bound*sqrt(1.+cam.lens*cam.lens))continue;
            }
            if(sol::worlds[i].radius*h>.6*cam.lens*distance)visible.push_back({i,distance});
        }
        std::sort(visible.begin(),visible.end(),[](auto a,auto b){return a.distance>b.distance;});
        if(visible.size()>8)visible.erase(visible.begin(),visible.end()-8);
        set("solarEye",cam.pos*(1./sol::worlds[0].radius));
        set("stellar",0);
        set("worldCount",int(visible.size()));
        for(int k=0;k<int(visible.size());k++){
            int i=visible[k].id;
            auto& body=sol::worlds[i];
            string index="["+std::to_string(k)+"]";
            V center=physical?light::center(i):sol::center(i);
            set(("offsets"+index).c_str(),(cam.pos-center)*(1./body.radius));
            set(("materials"+index).c_str(),V{double(i),body.tilt,body.meridian});
            set(("epochs"+index).c_str(),sol::start(i));
            set(("spins"+index).c_str(),light::spin(i));
            set(("radii"+index).c_str(),body.radius);
            set(("suns"+index).c_str(),center.unit()*-1.);
            ActiveTexture(GL_TEXTURE6+k);
            glBindTexture(GL_TEXTURE_2D,maps[i]);
        }
    }
    void drawOrbits(const Camera& cam,bool aligned){
        glBegin(GL_QUADS);
        for(int i=1;i<sol::count;i++){
            auto circle=orbits::circle(i,aligned);
            double distance=(circle.origin-cam.pos).length();
            double pixels=circle.radius*h/(2.*cam.lens*std::max(1.,distance));
            double opacity=orbitOpacity*(sol::worlds[i].parent==sol::Sun?.32:.38)*ease((pixels-2.)/4.);
            if(opacity<=0.)continue;
            V color=orbits::tint(i);
            for(const auto& line:orbits::project(circle,cam,w,h)){
                double ax=line.a.x/(line.a.z*cam.lens)*h/w,ay=line.a.y/(line.a.z*cam.lens);
                double bx=line.b.x/(line.b.z*cam.lens)*h/w,by=line.b.y/(line.b.z*cam.lens);
                double dx=(bx-ax)*w*.5,dy=(by-ay)*h*.5,length=sqrt(dx*dx+dy*dy);
                if(length<1e-8)continue;
                double ox=-dy/length*2.2/w,oy=dx/length*2.2/h;
                auto vertex=[&](double x,double y,double z,double sign){
                    double fade=.45+.55/(1.+z/(2.*circle.radius));
                    glColor4d(color.x,color.y,color.z,opacity*fade);
                    glTexCoord2d(sign*1.1,z);
                    double depth=z/light::au;
                    glVertex4d((x+sign*ox)*depth,(y+sign*oy)*depth,0.,depth);
                };
                vertex(ax,ay,line.a.z,-1.);vertex(bx,by,line.b.z,-1.);
                vertex(bx,by,line.b.z,1.);vertex(ax,ay,line.a.z,1.);
            }
        }
        glEnd();glColor4f(1,1,1,1);
    }
    int w=0,h=0;
    Renderer(int seed) {
        glGenTextures(5,tex);
        GenFramebuffers(3,targets);
        GLuint noise; glGenTextures(1,&noise);
        ActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_3D,noise);
        TexStorage3D(GL_TEXTURE_3D,1,GL_RGBA8,128,128,128);
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        BindImageTexture(0,noise,0,GL_TRUE,0,GL_WRITE_ONLY,GL_RGBA8);
        use(program("noise.comp"));set("seed",seed);
        DispatchCompute(32,32,32);
        MemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);
        glEnable(GL_PROGRAM_POINT_SIZE);
        glEnable(GL_POINT_SPRITE);
        glDisable(GL_DITHER);
    }
    void resize(int width,int height) {
        if(w==width && h==height) return;
        w=width; h=height;
        for(int i=0;i<5;i++){
            ActiveTexture(GL_TEXTURE1+i);
            glBindTexture(GL_TEXTURE_2D,tex[i]);
            glTexImage2D(GL_TEXTURE_2D,0,i==3?GL_RGBA8:(i==2?GL_RGBA32F:GL_RGBA16F),w,h,0,GL_RGBA,GL_FLOAT,nullptr);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,i==2?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            for(int key:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D,key,GL_CLAMP_TO_EDGE);
            if(i==2) GenerateMipmap(GL_TEXTURE_2D);
            BindFramebuffer(GL_FRAMEBUFFER,targets[i==2||i==3?i-1:0]);
            GLenum slot=i==4?GL_COLOR_ATTACHMENT2:i==1?GL_COLOR_ATTACHMENT1:GL_COLOR_ATTACHMENT0;
            FramebufferTexture2D(GL_FRAMEBUFFER,slot,GL_TEXTURE_2D,tex[i],0);
            if(CheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
                throw runtime_error("Framebuffer allocation failed");
        }
    }
    void begin(){
        glViewport(0,0,w,h);
        BindFramebuffer(GL_FRAMEBUFFER,targets[1]);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    void triangle(){glDrawArrays(GL_TRIANGLES,0,3);}
    void sample(int id,const Camera& cam,double time,int index,double weight,const Settings& s){
        // A shared camera drives the stellar, cloud and galactic coordinates.
        bool connected=id<3;
        V local=(cam.pos-host)*(1./stellarRadius);
        double reveal=connected?ease(log(std::max(1.,local.length()/12.))/log(180.)):1.;
        double diskVisibility=connected?ease((cam.pos.length()-4.95)/14.):0.;
        auto uniforms=[&](){
            set("eye",cam.pos);set("forwardDir",cam.front);set("rightDir",cam.right);set("upDir",cam.up);
            set("frame",V{double(w),double(h),cam.lens});set("clockTime",time);
            if(id==3){
                Uniform1d(GetUniformLocation(current,"holeTime"),time);
                set("dustCount",dustCount);set("cloudAmount",1.);
            }
            set("scene",connected?1:id);set("quality",s.quality);set("seed",s.seed);
            if(connected){
                set("hostCenter",host);set("hostOffset",host-cam.pos);
                set("solarEye",local);set("reveal",reveal);
                set("diskEye",diskPosition(cam.pos));set("diskScale",diskScale);
                set("diskVisibility",diskVisibility);
            }
            set("iteration",index);set("morph",s.morph);set("stellar",s.stellar);
            set("lightFlight",int(id==light::scene));
        };
        BindFramebuffer(GL_FRAMEBUFFER,targets[0]);
        GLenum mrt[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1,GL_COLOR_ATTACHMENT2};
        DrawBuffers(connected?3:2,mrt);
        if(id>=countScenes){
            if(!systemProgram)prepareSystem();
            use(systemProgram);uniforms();systemUniforms(cam,id==light::scene);
            set("clockTime",id==light::scene?time:sol::start(id-countScenes)+time);
        }else {use(scene);uniforms();}
        triangle();
        if(id>=countScenes && orbitOpacity>0.){
            DrawBuffers(1,mrt);
            use(orbitProgram);uniforms();systemUniforms(cam,id==light::scene);
            glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
            drawOrbits(cam,id==light::scene);
            glDisable(GL_BLEND);DrawBuffers(2,mrt);
        }
        glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);
        if((connected && reveal>0.) || id==4){
            // Neither extinction texture can be attached during the catalog passes.
            DrawBuffers(1,mrt);
            FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,0,0);
            FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT2,GL_TEXTURE_2D,0,0);
            use(stars);uniforms();
            set("catalog",connected?1:4);
            glDrawArrays(GL_POINTS,0,connected?95000:4200);
            if(diskVisibility>0.){
                set("catalog",2);
                glDrawArrays(GL_POINTS,0,1850000);
            }
            FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,tex[1],0);
            FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT2,GL_TEXTURE_2D,tex[4],0);
        }
        if(id==3){
            DrawBuffers(1,mrt);
            FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,0,0);
            FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT2,GL_TEXTURE_2D,0,0);
            glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            use(debris);uniforms();
            glDrawArrays(GL_POINTS,0,dustCount+rockCount);
            FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,tex[1],0);
            FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT2,GL_TEXTURE_2D,tex[4],0);
            glBlendFunc(GL_ONE,GL_ONE);
        }
        BindFramebuffer(GL_FRAMEBUFFER,targets[1]);
        use(sum);set("weight",weight);triangle();
        glDisable(GL_BLEND);
    }
    void finish(double ev,int outWidth=0,int outHeight=0,double cinematic=0.) {
        BindFramebuffer(GL_FRAMEBUFFER,outWidth?0:targets[2]);
        if(outWidth) glViewport(0,0,outWidth,outHeight);
        ActiveTexture(GL_TEXTURE3);GenerateMipmap(GL_TEXTURE_2D);
        use(post);set("exposure",exp2(ev));set("cinematic",cinematic);triangle();
        if(auto e=glGetError()) throw runtime_error("OpenGL error "+std::to_string(e));
    }
    void save(const fs::path& path) {
        std::vector<BYTE> pixels(w*h*4);
        glReadPixels(0,0,w,h,GL_BGRA,GL_UNSIGNED_BYTE,pixels.data());
        Gdiplus::Bitmap bitmap(w,h,-w*4,PixelFormat32bppARGB,pixels.data()+(h-1)*w*4);
        CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
        if(!path.parent_path().empty()) fs::create_directories(path.parent_path());
        if(bitmap.Save(path.c_str(),&png,nullptr)!=Gdiplus::Ok) throw runtime_error("Cannot save "+path.string());
        std::cout<<path.string()<<std::endl;
    }
};
