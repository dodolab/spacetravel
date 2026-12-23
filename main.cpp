#include "gui.h"
#include <chrono>
#include <iomanip>

using Clock=std::chrono::steady_clock;
double elapsed(Clock::time_point t){return std::chrono::duration<double>(Clock::now()-t).count();}
int wheel=0;
namespace light {
double loadProgress(){
    std::ifstream file("out/light-flight.state");double phase=0.;
    return file>>phase && std::isfinite(phase) && phase>=0. && phase<1.?phase:0.;
}
void saveProgress(double phase){
    try{
        fs::create_directories("out");
        fs::path temporary="out/light-flight-"+std::to_string(GetCurrentProcessId())+".tmp",destination="out/light-flight.state";
        {std::ofstream file(temporary);file<<std::setprecision(17)<<std::clamp(phase,0.,1.)<<'\n';if(!file)return;}
        MoveFileExW(temporary.c_str(),destination.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    }catch(const std::exception&){/* A failed checkpoint must not interrupt playback. */}
}
}
gui::Overlay panel;
LRESULT CALLBACK windowProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_CLOSE){PostQuitMessage(0);return 0;}
    if(panel.mouse(hwnd,msg,l))return 0;
    if(msg==WM_MOUSEWHEEL){wheel+=GET_WHEEL_DELTA_WPARAM(w)/120;return 0;}
    if(msg==WM_SETCURSOR && LOWORD(l)==HTCLIENT){
        SetCursor(panel.open?LoadCursor(nullptr,IDC_ARROW):nullptr);
        return TRUE;
    }
    return DefWindowProc(hwnd,msg,w,l);
}
struct Options:Settings {
    int width=1920,height=1080,samples=1,benchmark=0,id=0,frames=0;
    double phase=0,rate=1,scale=1;
    string output,preview;
    bool window=false,all=false,resume=true,explicitPhase=false;
    Options(int argc,char** argv){
        for(int i=1;i<argc;i++){
            string k=argv[i];
            auto next=[&](){if(++i>=argc) throw runtime_error("Missing value for "+k);return string(argv[i]);};
            if(k=="--width") width=stoi(next());
            else if(k=="--height")height=stoi(next());
            else if(k=="--scene"){
                id=stoi(next())-1;
                if(id<0||id>=countScenes)throw runtime_error("Expected --scene 1..5");
            }
            else if(k=="--solar")id=countScenes;
            else if(k=="--light-speed")id=light::scene;
            else if(k=="--restart")resume=false;
            else if(k=="--body"){
                string name=next();
                int i=0;
                while(i<sol::count&&_stricmp(name.c_str(),sol::worlds[i].name))++i;
                if(i==sol::count)throw runtime_error("Unknown Solar System body: "+name);
                id=countScenes+i;
            }
            else if(k=="--phase"){phase=stod(next());explicitPhase=true;}
            else if(k=="--quality")quality=stoi(next());
            else if(k=="--samples")samples=stoi(next());
            else if(k=="--seed")seed=stoi(next());
            else if(k=="--morph")morph=stoi(next());
            else if(k=="--stellar")stellar=stoi(next());
            else if(k=="--ev")ev=stod(next());
            else if(k=="--rate")rate=stod(next());
            else if(k=="--scale")scale=stod(next());
            else if(k=="--bench")benchmark=stoi(next());
            else if(k=="--frames")frames=stoi(next());
            else if(k=="--capture")output=next();
            else if(k=="--preview-ui" && gui::Overlay::enabled)preview=next();
            else if(k=="--all")all=true;
            else if(k=="--window")window=true;
            else throw runtime_error("Unknown argument "+k+"; see README.md");
        }
        if(!preview.empty() && (output.empty()||all||benchmark||(preview!="flight"&&preview!="keys")))
            throw runtime_error("Use --preview-ui flight|keys with a single --capture image");
        if(width<64||height<64||width>8192||height>8192||samples<1||samples>4096||
           benchmark<0||frames<0||quality<0||quality>2||morph<0||morph>3||
           stellar<0||stellar>2||!(phase>=0&&phase<=1&&rate>0&&rate<=100&&scale>=.25&&scale<=2&&abs(ev)<=12))
            throw runtime_error("Argument out of range; see README.md");
        if(id==light::scene && resume && !explicitPhase && output.empty() && !benchmark && !frames)
            phase=light::loadProgress();
    }
};
gui::View panelView(const Options& opt,int id,double phase,bool manual=false,bool paused=false){
    gui::View view{id,int(std::round(phase*gui::trackWidth)),opt.quality,opt.morph,opt.stellar,
                   opt.rate,opt.ev,manual,paused};
    if(id==light::scene){
        double time=std::clamp(phase,0.,1.)*light::seconds;
        view.elapsedSeconds=int(time);view.encounter=light::tracked(time);
    }
    return view;
}
void offline(Renderer& r,Options& opt){
    r.resize(opt.width,opt.height);
    int first=opt.id==light::scene?light::scene:opt.id<countScenes?0:countScenes;
    int end=first==light::scene?first+1:first?countScenes+sol::count:countScenes;
    auto frame=[&](int id,double t,int n){
        r.begin();
        for(int i=0;i<n;i++)r.sample(id,pose(id,t),secondsFor(id)*t,i,1./n,opt);
        r.finish(opt.ev,0,0,id==3?1.:0.);
    };
    if(opt.benchmark){
        int n=opt.quality==2?2:1;
        std::cout<<opt.width<<'x'<<opt.height<<" quality "<<opt.quality<<" spp "<<n<<" frames "<<opt.benchmark<<'\n';
        for(int j=first;j<end;j++){
            for(int i=0;i<8;i++) frame(j,.35+i*.01,n);
            glFinish();
            std::vector<double> times;
            double total=0;
            for(int i=0;i<opt.benchmark;i++){
                auto start=Clock::now();
                frame(j,(i+.5)/opt.benchmark,n);glFinish();
                times.push_back(1000*elapsed(start));total+=times.back();
            }
            std::sort(times.begin(),times.end());
            std::cout<<shotName(j)<<" mean "<<total/times.size()<<" ms p95 "<<times[int(.95*times.size())]
                     <<" ms "<<1000*times.size()/total<<" fps"<<std::endl;
        }
    }else if(opt.all && opt.id==light::scene){
        for(int i=0;i<light::count;i++){
            string name="light-"+std::to_string(i)+"-"+sol::worlds[light::bodies[i]].name;
            if(i){
                frame(light::scene,(light::route().encounters[i]+sol::worlds[light::bodies[i]].radius*3./light::c)/light::seconds,opt.samples);
                r.save(fs::path(opt.output)/(name+"-approach.png"));
            }
            frame(light::scene,light::previewTime(i)/light::seconds,opt.samples);
            r.save(fs::path(opt.output)/(name+".png"));
        }
    }else if(opt.all){
        for(int j=first;j<end;j++) for(int i=0;i<3;i++){
            frame(j,first?.08+.26*i:.14+.36*i,opt.samples);
            r.save(fs::path(opt.output)/(shotName(j)+std::to_string(i)+".png"));
        }
    }else{
        frame(opt.id,opt.phase,opt.samples);
        if(!opt.preview.empty()){
            panel.help=opt.preview=="keys";
            panel.draw(r,r.w,r.h,1.f,{-1,-1},panelView(opt,opt.id,opt.phase));
        }
        r.save(opt.output);
    }
}
void play(HWND hwnd,HDC dc,Renderer& r,Options opt){
    int id=opt.id,history=0;
    double phase=opt.phase,anim=phase*secondsFor(id),velocity=1,returning=0;
    Camera cam=pose(id,phase);
    Camera saved=cam;
    bool manual=false,paused=false,regainedFocus=false;
    const bool scripted=opt.frames>0;
    auto persist=[&](){if(id==light::scene && !scripted)light::saveProgress(phase);};
    if(id==light::scene){light::route();if(!r.systemProgram)r.prepareSystem();}
    const float dpi=GetDeviceCaps(dc,LOGPIXELSX)/96.f;
    bool held[256]={};
    V drift;
    auto last=Clock::now();
    auto lastSave=last;
    EXECUTION_STATE powerState=0;
    struct RestorePower { ~RestorePower(){SetThreadExecutionState(ES_CONTINUOUS);} } restorePower;
    ShowWindow(hwnd,SW_SHOW);SetForegroundWindow(hwnd);
    SetPropW(hwnd,L"Voyage.Ready",reinterpret_cast<HANDLE>(1));
    auto key=[&](int code){return GetForegroundWindow()==hwnd && (GetAsyncKeyState(code)&0x8000)!=0;};
    auto tap=[&](int code){
        bool down=key(code),edge=down&&!held[code];
        held[code]=down;return edge;
    };
    while(true){
        MSG msg;
        while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT){persist();return;}
            TranslateMessage(&msg);DispatchMessage(&msg);
        }
        EXECUTION_STATE desiredPower=ES_CONTINUOUS;
        if(id==light::scene && !paused && !manual && phase<1.){
            desiredPower|=ES_SYSTEM_REQUIRED;
            if(!IsIconic(hwnd))desiredPower|=ES_DISPLAY_REQUIRED;
        }
        if(desiredPower!=powerState){SetThreadExecutionState(desiredPower);powerState=desiredPower;}
        if(id==light::scene && IsIconic(hwnd)){
            double tick=elapsed(last);last=Clock::now();
            if(!paused&&!manual){phase=light::advance(phase,tick,opt.rate);anim=phase*light::seconds;}
            if(!scripted&&elapsed(lastSave)>15.){persist();lastSave=Clock::now();}
            Sleep(50);continue;
        }
        if((id!=light::scene||manual) && ((GetForegroundWindow()!=hwnd&&!opt.frames)||IsIconic(hwnd))){
            regainedFocus=true;
            WaitMessage();last=Clock::now();continue;
        }
        double wallDt=elapsed(last),dt=std::min(.075,wallDt);last=Clock::now();
        int command=panel.command;
        panel.command=0;
        auto action=[&](int code){return tap(code)||code==command;};
        bool wasOpen=panel.open;
        if(action(VK_ESCAPE)){
            if(!panel.help){persist();return;}
            panel.toggle(true);
        }
        if(gui::Overlay::enabled){
            if(action(VK_F1))panel.toggle(true);
            if(action(VK_TAB))panel.toggle(false);
        }
        int oldID=id,oldQuality=opt.quality,oldMorph=opt.morph,oldStellar=opt.stellar;
        double previousRate=opt.rate;
        bool wasManual=manual,wasPaused=paused,wasReturning=returning>0.;
        int jump=-1;
        double lightSeek=-1.;
        for(int i=0;i<=countScenes;i++)if(action('1'+i))jump=i;
        if(action('7')){jump=light::scene;lightSeek=0.;}
        if(action('R') && id==light::scene){jump=light::scene;lightSeek=light::loadProgress();}
        if(command==gui::normalLightSpeed)opt.rate=1.;
        if(command>=gui::selectBody && command<gui::selectBody+sol::count)
            jump=countScenes+command-gui::selectBody;
        if(command>=gui::selectEncounter && command<gui::selectEncounter+light::count){
            jump=light::scene;lightSeek=light::previewTime(command-gui::selectEncounter)/light::seconds;
        }
        int step=int(action(VK_NEXT))-int(action(VK_PRIOR));
        if(step&&id==light::scene){
            jump=light::scene;lightSeek=light::previewTime(light::adjacent(phase*light::seconds,step))/light::seconds;
        }else if(step&&id>=countScenes)jump=countScenes+(id-countScenes+step+sol::count)%sol::count;
        if(jump>=0){
            persist();
            id=jump;anim=phase=returning=0;manual=false;drift={};cam=pose(id,phase);history=0;
            if(id==light::scene){
                phase=std::max(0.,lightSeek);anim=phase*light::seconds;cam=pose(id,phase);
                if(oldID!=light::scene || lightSeek==0.)opt.rate=1.;
                if(lightSeek==0.)paused=false;
                if(!r.systemProgram)r.prepareSystem();
                last=Clock::now();
            }
        }
        if(action(VK_SPACE))paused=!paused;
        if(action('M')){
            manual=!manual;drift={};saved=cam;returning=manual?0.:1.;
            panel.setManual(manual);
        }
        bool seeking=panel.seekTo>=0.||panel.dragging;
        if(panel.seekTo>=0.){
            phase=std::min(id==light::scene?1.:.999999,panel.seekTo);panel.seekTo=-1.;
            anim=phase*secondsFor(id);manual=false;drift={};returning=0.;history=0;
        }
        if(wasOpen!=panel.open){
            SetCursor(panel.open?LoadCursor(nullptr,IDC_ARROW):nullptr);
            if(!panel.open)panel.hintUntil=GetTickCount64()+3500;
        }
        bool recenter=!wasManual||wasOpen!=panel.open||regainedFocus;
        regainedFocus=false;
        if(action('G'))opt.morph=(opt.morph+1)%4;
        if(action('T'))opt.stellar=(opt.stellar+1)%3;
        if(action('Q'))opt.quality=(opt.quality+1)%3;
        if(action(VK_OEM_PLUS))opt.ev=std::min(8.,opt.ev+.25);
        if(action(VK_OEM_MINUS))opt.ev=std::max(-8.,opt.ev-.25);
        if(action(VK_OEM_4))opt.rate=std::max(.125,opt.rate/2);
        if(action(VK_OEM_6))opt.rate=std::min(16.,opt.rate*2);
        bool still=action(VK_F12);
        RECT rect;GetClientRect(hwnd,&rect);
        int w=rect.right,h=rect.bottom;
        if(!w||!h)continue;
        if(id==light::scene){
            if(!wasPaused&&!wasManual&&!seeking&&jump<0)
                phase=light::advance(phase,wallDt,previousRate);
            anim=phase*light::seconds;
        }else if(!paused&&!seeking)anim+=dt*opt.rate;
        if(returning>0.){
            returning=std::max(0.,returning-dt/1.6);
            cam=pose(id,phase);
        }else if(manual){
            POINT pt{w/2,h/2},cursor;ClientToScreen(hwnd,&pt);GetCursorPos(&cursor);
            if(id>=countScenes&&key('H'))cam.focus({},dt);
            else if(id<3 && key('H'))cam.focus(host,dt);
            else if(key('F'))cam.focus(id==light::scene?light::center(light::bodies[light::tracked(anim)]):
                                      id>=countScenes?sol::center(id-countScenes):focusTarget(id),dt);
            else if(!panel.open&&!recenter)cam.turn((cursor.x-pt.x)*.0015,(pt.y-cursor.y)*.0015);
            if(!panel.open)SetCursorPos(pt.x,pt.y);
            velocity=std::clamp(velocity*pow(1.35,wheel),.005,100.);
            V request=cam.front*(key('W')-key('S'))+cam.right*(key('D')-key('A'))+cam.up*(key('E')-key('C'));
            double throttle=velocity*(key(VK_SHIFT)?5:1);
            if(id<3)moveCloudCamera(cam,drift,request,throttle,dt);
            else if(id==light::scene)sol::move(cam,drift,request,throttle,dt,light::center);
            else if(id>=countScenes)sol::move(cam,drift,request,throttle,dt);
            else{
                drift=drift+(request.unit()*(speed[id]*throttle)-drift)*(1-exp(-6*dt));
                cam.pos=cam.pos+drift*dt;
            }
            if(id==3 && cam.pos.length()<1.55)cam.pos=cam.pos.unit()*1.55;
            if(id==4)for(auto [center,radius]:{std::pair{planet,.875},std::pair{V{-1.36,-.05,-.68},.09}}){
                V diff=cam.pos-center;
                if(diff.length()<radius)cam.pos=center+diff.unit()*radius;
            }
        }else{
            if(id!=light::scene&&!paused&&!seeking)phase+=dt*opt.rate/secondsFor(id);
            if(id==light::scene)phase=std::min(1.,phase);
            else if(phase>=1&&id>=countScenes){
                if(id==countScenes+sol::Pluto)phase=1.;
                else{
                    anim=(phase-1)*secondsFor(id);
                    phase=anim/secondsFor(++id);
                }
            }else if(id<countScenes)advanceDeepSpace(id,phase,anim);
            cam=pose(id,phase);
        }
        wheel=0;
        if(id==light::scene && !scripted && elapsed(lastSave)>15.){persist();lastSave=Clock::now();}
        double overlap=id<countScenes?overlapAfter(id):0.;
        double blend=manual||overlap==0.?0.:ease(1.-(1.-phase)*duration[id]/overlap);
        double back=ease(returning);
        int rw=std::max(1,int(w*opt.scale)),rh=std::max(1,int(h*opt.scale));
        // Reuse only a genuinely stationary view. Accumulation is in linear light.
        if(!paused||manual||returning>0.||wasReturning||wasManual||!wasPaused||oldID!=id||
           oldMorph!=opt.morph||oldStellar!=opt.stellar||oldQuality!=opt.quality||rw!=r.w||rh!=r.h)
            history=0;
        r.resize(rw,rh);
        if(history==0)r.begin();
        else glViewport(0,0,rw,rh);
        int n=std::min(64-history,still?16:(opt.quality==2?2:1));
        for(int i=history;i<history+n;i++){
            if(back>0)r.sample(id,saved,anim,i,back,opt);
            r.sample(id,cam,anim,i,(1.-blend)*(1.-back),opt);
            if(blend>0){
                int next=(id+1)%5;
                double time=overlap-(1-phase)*duration[id];
                r.sample(next,flight(next,time/duration[next]),time,i,blend*(1.-back),opt);
            }
        }
        history+=n;
        double ev=opt.ev-std::log2(double(history));
        double cinematic=id==3?1.-blend:id==2?blend:0.;
        if(still){
            r.finish(ev,0,0,cinematic);
            r.save(fs::path("captures")/(shotName(id)+std::to_string(GetTickCount64())+".png"));
            panel.savedUntil=GetTickCount64()+1800;
        }
        r.finish(ev,w,h,cinematic);
        if(gui::Overlay::enabled){
            POINT pointer;GetCursorPos(&pointer);ScreenToClient(hwnd,&pointer);
            panel.draw(r,w,h,dpi,pointer,panelView(opt,id,phase,manual,paused));
        }
        if(!SwapBuffers(dc))throw runtime_error("Presentation failed");
        if(opt.frames>0 && --opt.frames==0){
            if(id==light::scene)std::cout<<"Light-speed clock: "<<std::setprecision(12)<<anim<<" s; "<<opt.rate<<" c\n";
            return;
        }
    }
}
int main(int argc,char** argv)try{
    Options opt(argc,argv);
    bool batch=!opt.output.empty()||opt.benchmark;
    SetProcessDPIAware();
    WNDCLASS wc{};wc.style=CS_OWNDC;wc.lpfnWndProc=windowProc;wc.hInstance=GetModuleHandle(nullptr);
    wc.lpszClassName="VoyageGL";RegisterClass(&wc);
    HWND hwnd=CreateWindow(wc.lpszClassName,gui::Overlay::enabled?"Voyage - Flight controls":"Voyage",
        opt.window?WS_OVERLAPPEDWINDOW:WS_POPUP,0,0,
        batch?64:opt.window?opt.width:GetSystemMetrics(SM_CXSCREEN),
        batch?64:opt.window?opt.height:GetSystemMetrics(SM_CYSCREEN),0,0,wc.hInstance,0);
    HDC dc=GetDC(hwnd);
    PIXELFORMATDESCRIPTOR p{};p.nSize=sizeof p;p.nVersion=1;p.iPixelType=PFD_TYPE_RGBA;
    p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;p.cColorBits=32;
    if(!SetPixelFormat(dc,ChoosePixelFormat(dc,&p),&p)||!wglMakeCurrent(dc,wglCreateContext(dc)))
        throw runtime_error("Cannot start OpenGL");
    std::cout<<glGetString(GL_RENDERER)<<" | "<<glGetString(GL_VERSION)<<std::endl;
    if(auto interval=reinterpret_cast<BOOL(WINAPI*)(int)>(wglGetProcAddress("wglSwapIntervalEXT")))interval(batch?0:1);
    ULONG_PTR token;Gdiplus::GdiplusStartupInput in;
    Gdiplus::GdiplusStartup(&token,&in,nullptr);
    Renderer renderer(opt.seed);
    if(batch)offline(renderer,opt);else play(hwnd,dc,renderer,opt);
    Gdiplus::GdiplusShutdown(token);
    return 0;
}catch(const std::exception& err){
    if(gui::Overlay::enabled)MessageBoxA(nullptr,err.what(),"Voyage",MB_OK|MB_ICONERROR);
    std::cerr<<err.what()<<std::endl;return 1;
}
