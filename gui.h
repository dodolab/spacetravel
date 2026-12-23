#pragma once
#include "renderer.h"
#include <cwchar>

namespace gui {
using namespace Gdiplus;
using std::wstring;

// Mouse actions reuse the same virtual keys as the flight controls.
constexpr int seek=256,selectBody=257;
constexpr int selectEncounter=selectBody+sol::count,normalLightSpeed=selectEncounter+light::count;
constexpr int width=328,height=620,trackX=20,trackWidth=288;
constexpr ARGB ink=0xffeff5fa,muted=0xffa8b9c9,accent=0xff88e1d3,
               surface=0xff1b2836,hover=0xff304354,selected=0xff1b4146;
constexpr const wchar_t* destinations[]={L"Stellar encounter",L"Nebula",L"Galaxy",L"Black hole",L"Interstellar drift"};
constexpr const wchar_t* qualities[]={L"Fast",L"High",L"Extreme"};
constexpr const wchar_t* galaxies[]={L"Spiral",L"Elliptical",L"Barred spiral",L"Irregular"};
constexpr const wchar_t* spectra[]={L"Gold",L"Cool red",L"Blue-white"};

struct View {
    int id,progress,quality,morph,stellar;
    double rate,ev;
    bool manual,paused,help=false,saved=false;
    int hot=0;
    int elapsedSeconds=-1;
    int encounter=-1;
    bool operator==(const View&)const=default;
};
struct Target {
    int command;
    RectF rect;
};

inline wstring number(double x){
    wchar_t buf[32];
    std::swprintf(buf,32,L"%.4g",x);
    return buf;
}
inline wstring timecode(int t){
    wchar_t buf[16];
    if(t>=3600)std::swprintf(buf,16,L"%d:%02d:%02d",t/3600,t/60%60,t%60);
    else std::swprintf(buf,16,L"%d:%02d",t/60,t%60);
    return buf;
}

// Render into a small premultiplied bitmap only when the panel changes.
// The hit rectangles come from the same logical layout as the graphics.
struct Painter {
    Graphics& g;
    std::vector<Target>& hits;
    const View& v;
    FontFamily family{L"Segoe UI"};
    void box(RectF r,ARGB color,float radius=6){
        SolidBrush brush(color);
        float d=2*std::min(radius,.5f*std::min(r.Width,r.Height));
        if(d<=0){g.FillRectangle(&brush,r);return;}
        GraphicsPath shape;
        shape.AddArc(r.X,r.Y,d,d,180.f,90.f);
        shape.AddArc(r.GetRight()-d,r.Y,d,d,270.f,90.f);
        shape.AddArc(r.GetRight()-d,r.GetBottom()-d,d,d,0.f,90.f);
        shape.AddArc(r.X,r.GetBottom()-d,d,d,90.f,90.f);
        shape.CloseFigure();
        g.FillPath(&brush,&shape);
    }
    void text(const wstring& s,RectF r,float px=14,ARGB color=ink,
              StringAlignment align=StringAlignmentNear,bool bold=false){
        Font font(&family,px,bold?FontStyleBold:FontStyleRegular,UnitPixel);
        StringFormat format;
        format.SetAlignment(align);
        format.SetLineAlignment(StringAlignmentCenter);
        format.SetFormatFlags(StringFormatFlagsNoWrap);
        SolidBrush brush(color);
        g.DrawString(s.c_str(),-1,&font,r,&format,&brush);
    }
    void button(int key,RectF rect,const wstring& label,bool active=false){
        hits.push_back({key,rect});
        box(rect,key&&key==v.hot?hover:active?selected:surface);
        text(label,rect,13,active?accent:ink,StringAlignmentCenter,true);
    }
    void heading(const wchar_t* s,float y){
        text(s,{19,y,290,20},11,accent,StringAlignmentNear,true);
    }
    void header(){
        box({0,0,width,height},0x88557383,16);
        box({1,1,width-2,height-2},0xf50a131e,15);
        Pen orbit(accent,1.5f);
        auto state=g.Save();
        g.TranslateTransform(34,28);
        g.RotateTransform(-28);
        g.DrawEllipse(&orbit,-16.f,-6.f,32.f,12.f);
        box({-7,-7,14,14},accent,7);
        g.Restore(state);
        text(L"Voyage",{58,8,140,38},21,ink,StringAlignmentNear,true);
        button(VK_TAB,{222,14,88,28},L"Hide   Tab");
        button(v.help?VK_F1:0,{18,54,143,34},L"Flight",!v.help);
        button(v.help?0:VK_F1,{167,54,143,34},L"Key map   F1",v.help);
    }
    void setting(float y,const wchar_t* label,int dec,int inc,const wstring& value){
        text(label,{20,y,130,29},14,muted);
        if(dec){
            button(dec,{152,y,32,29},L"\u2212");
            text(value,{184,y,92,29},14,ink,StringAlignmentCenter,true);
            button(inc,{276,y,32,29},L"+");
        }else{
            button(inc,{152,y,156,29},value+L"   \u203a");
        }
    }
    void controls(){
        bool voyage=v.id==light::scene,solar=v.id>=countScenes&&!voyage;
        double travel=v.elapsedSeconds>=0?v.elapsedSeconds:double(v.progress)*light::seconds/trackWidth;
        button(solar||voyage?'1':0,{18,95,94,26},L"Deep space",!solar&&!voyage);
        button('6',{117,95,94,26},L"Solar   6",solar);
        button('7',{216,95,94,26},L"Light   7",voyage);
        if(voyage){
            int tracked=v.encounter>=0?v.encounter:light::tracked(travel);
            string name=sol::worlds[light::bodies[tracked]].name;
            button(VK_PRIOR,{18,127,39,30},L"\u2039");
            button(VK_NEXT,{271,127,39,30},L"\u203a");
            text(travel>=light::seconds?L"Voyage complete":L"Passed: "+wstring(name.begin(),name.end()),
                 {59,126,210,30},16,accent,StringAlignmentCenter,true);
            for(int i=1;i<light::count;i++){
                string body=sol::worlds[light::bodies[i]].name;
                button(selectEncounter+i,{18.f+99*((i-1)%3),162.f+31*((i-1)/3),94,28},
                       wstring(body.begin(),body.end()),i==tracked);
            }
            button('7',{18,257,94,27},L"Restart");
            button('R',{117,257,94,27},L"Resume");
            button(normalLightSpeed,{216,257,94,27},L"1 c",v.rate==1.);
        }else if(solar){
            int n=v.id-countScenes;
            auto label=[](int i){
                string name=sol::worlds[i].name;
                return wstring(name.begin(),name.end());
            };
            button(VK_PRIOR,{18,127,39,30},L"\u2039");
            button(VK_NEXT,{271,127,39,30},L"\u203a");
            text(label(n)+L"    "+std::to_wstring(n+1)+L" / "+std::to_wstring(sol::count),
                 {59,126,210,30},16,accent,StringAlignmentCenter,true);
            int first=n/9*9;
            for(int i=0;i<9 && first+i<sol::count;i++)
                button(selectBody+first+i,{18.f+99*(i%3),162.f+31*(i/3),94,28},label(first+i),first+i==n);
            for(int i=0;i<3;i++)
                button(selectBody+9*i,{18.f+99*i,257,94,27},
                    i==0?L"Inner":i==1?L"Giants":L"Outer",first==9*i);
        }else for(int i=0;i<countScenes;++i){
            float y=124+32*i;
            RectF r{16,y,296,31};
            hits.push_back({'1'+i,r});
            if(i==v.id||v.hot=='1'+i)box(r,i==v.id?selected:hover);
            text(std::to_wstring(i+1),{22,y,28,31},13,i==v.id?accent:muted,StringAlignmentCenter,true);
            text(destinations[i],{58,y,210,31},14,i==v.id?accent:ink);
            if(i==v.id)box({289,y+12,7,7},accent,4);
        }
        text(v.manual?L"Free flight":voyage?L"Light-speed voyage":loopsScene(v.id)?L"Endless cinematic":L"Cinematic tour",
             {19,290,155,24},13,muted);
        int seconds=int(secondsFor(v.id));
        text(timecode(voyage?int(travel):v.progress*seconds/trackWidth)+L"  /  "+timecode(seconds),
             {167,290,143,24},13,muted,StringAlignmentFar);
        hits.push_back({seek,{15,314,298,20}});
        box({trackX,322,trackWidth,4},hover,2);
        if(v.progress>0)box({trackX,322,float(v.progress),4},accent,2);
        box({float(trackX+v.progress-5),319,10,10},v.hot==seek?ink:accent,5);
        button(VK_SPACE,{18,341,90,34},v.paused?L"Play":L"Pause",v.paused);
        button('M',{114,341,94,34},v.manual?L"Auto tour":L"Manual",v.manual);
        button(VK_F12,{214,341,96,34},v.saved?L"Saved":L"Capture",v.saved);
        heading(L"IMAGE & TIME",389);
        setting(415,L"Quality",0,'Q',qualities[v.quality]);
        setting(450,voyage?L"Route speed":L"Time rate",VK_OEM_4,VK_OEM_6,number(v.rate)+(voyage?L" c":L"\u00d7"));
        setting(485,L"Exposure",VK_OEM_MINUS,VK_OEM_PLUS,number(v.ev)+L" EV");
        if(voyage){
            heading(L"FLIGHT TELEMETRY",520);
            double distance=light::route().position(travel).length()/light::au;
            text(L"From Sun: "+number(distance)+L" AU",{19,542,294,22},13,ink);
            text(L"Remaining "+timecode(std::max(0,int(light::seconds-travel)))+L"  \u00b7  Planned orbits",
                 {19,565,294,22},12,muted);
        }else if(solar){
            auto& body=sol::worlds[v.id-countScenes];
            string parent=sol::worlds[body.parent].name;
            wstring type=body.parent?L"Moon of "+wstring(parent.begin(),parent.end()):
                         v.id==countScenes?L"Star":v.id==countScenes+sol::Ceres||v.id==countScenes+sol::Pluto?
                         L"Dwarf planet":L"Planet";
            text(type+L"   \u00b7   Radius "+std::to_wstring(int(body.radius+.5))+L" km",{19,521,294,27},14,accent);
            text(L"Maps: Solar System Scope (CC BY 4.0),",{19,548,298,18},12,muted);
            text(L"NASA / JPL, USGS   \u00b7   Simulated positions",{19,566,298,18},12,muted);
        }else if(v.id==3){
            heading(L"ENDLESS BLACK HOLE",520);
            text(L"Wide orbit, ring details, disk flyby",{19,542,294,22},13,ink);
            text(L"4-minute loop  \u00b7  Press 1-3 or 5 to leave",{19,565,294,22},12,muted);
        }else{
            setting(520,L"Galaxy shape",0,'G',galaxies[v.morph]);
            setting(555,L"Star color",0,'T',spectra[v.stellar]);
        }
        text(v.manual?L"Right-click to fly":L"Click sky to hide panel",{19,588,196,25},12,muted);
        hits.push_back({VK_ESCAPE,{224,587,86,27}});
        text(L"Exit   Esc",{222,588,88,25},12,v.hot==VK_ESCAPE?ink:muted,StringAlignmentFar,true);
    }
    void keys(){
        float y=100;
        auto group=[&](const wchar_t* title){heading(title,y);y+=23;};
        auto row=[&](const wchar_t* key,const wchar_t* description){
            box({19,y,99,21},surface,4);
            text(key,{19,y,99,21},12,ink,StringAlignmentCenter,true);
            text(description,{129,y,187,21},13,ink);
            y+=22;
        };
        group(L"TOUR & DISPLAY");
        row(L"1 \u2013 5",L"Deep space destinations");
        row(L"6 / 7",L"Solar / light-speed tour");
        row(L"PgUp / PgDn",L"Previous / next body");
        row(L"Space",L"Pause / resume time");
        row(L"M",L"Manual / auto tour");
        row(L"[   ]",L"Slower / faster time");
        row(L"\u2212   +",L"Exposure down / up");
        row(L"Q",L"Cycle quality");
        row(L"G   /   T",L"Galaxy shape / star color");
        row(L"F12",L"Save clean screenshot");
        row(L"Tab   /   F1",L"Toggle panel / key map");
        row(L"Esc",L"Close key map, then exit");
        y+=7;
        group(L"MANUAL FLIGHT");
        row(L"Right-click",L"Release / capture mouse");
        row(L"Mouse",L"Look around");
        row(L"W   S",L"Forward / back");
        row(L"A   D",L"Strafe left / right");
        row(L"E   C",L"Up / down");
        row(L"Wheel",L"Adjust flight speed");
        row(L"Hold Shift",L"Boost speed 5\u00d7");
        row(L"Hold F",L"Track current subject");
        row(L"Hold H",L"Track home star (1\u20133, 6\u20137)");
    }
};

struct Overlay {
#ifdef VOYAGE_GUI
    static constexpr bool enabled=true;
#else
    static constexpr bool enabled=false;
#endif
    bool open=enabled,help=false,dragging=false;
    int command=0;
    double seekTo=-1;
    ULONGLONG savedUntil=0,hintUntil=0;
    float scale=1;
    int margin=16;
    std::vector<Target> hits;
    GLuint texture=0;
    int tw=0,th=0;
    View previous{};

    int hit(int x,int y)const{
        float u=(x-margin)/scale,v=(y-margin)/scale;
        if(u<0||u>=width||v<0||v>=height)return -1;
        for(auto& target:hits)if(target.rect.Contains(u,v))return target.command;
        return 0;
    }
    void scrub(int x){
        seekTo=std::clamp(((x-margin)/scale-trackX)/trackWidth,0.f,1.f);
    }
    void toggle(bool showKeys){
        help=showKeys&&!help;
        open=showKeys||!open;
        if(dragging){dragging=false;ReleaseCapture();}
    }
    void setManual(bool manual){
        if(!enabled)return;
        if(open==manual)toggle(false);
        help=false;
    }
    bool mouse(HWND hwnd,UINT msg,LPARAM lp){
        if(!enabled)return false;
        int x=short(LOWORD(lp)),y=short(HIWORD(lp));
        if(msg==WM_RBUTTONDOWN){command=VK_TAB;return true;}
        if(msg==WM_LBUTTONDOWN){
            int k=open?hit(x,y):-1;
            if(k==seek){dragging=true;SetCapture(hwnd);scrub(x);}
            else command=k<0?VK_TAB:k;
            return true;
        }
        if(msg==WM_CAPTURECHANGED)dragging=false;
        if(dragging && (msg==WM_MOUSEMOVE||msg==WM_LBUTTONUP)){
            scrub(x);
            if(msg==WM_LBUTTONUP){dragging=false;ReleaseCapture();}
            return true;
        }
        return false;
    }
    void draw(Renderer& r,int w,int h,float dpi,POINT pointer,View view){
        if(!enabled)return;
        auto now=GetTickCount64();
        view.saved=now<savedUntil;
        if(!open && view.id!=light::scene && !view.saved && now>=hintUntil)return;
        int panelHeight=open?height:40;
        scale=std::min({dpi,(w-8.f)/width,(h-8.f)/panelHeight});
        if(scale<=0)return;
        margin=std::max(0,int(std::min({16*scale,(w-width*scale)/2,(h-panelHeight*scale)/2})));
        view.help=help;
        view.hot=!open?0:dragging?seek:hit(pointer.x,pointer.y);
        int pw=int(ceil(width*scale)),ph=int(ceil((open?height:40)*scale));
        r.use(0);
        r.ActiveTexture(GL_TEXTURE0);
        if(!texture)glGenTextures(1,&texture);
        glBindTexture(GL_TEXTURE_2D,texture);
        if(tw!=pw||th!=ph||!(previous==view)){
            std::vector<BYTE> pixels(pw*ph*4);
            Bitmap bitmap(pw,ph,pw*4,PixelFormat32bppPARGB,pixels.data());
            hits.clear();
            {
                Graphics g(&bitmap);
                g.ScaleTransform(scale,scale);
                g.SetSmoothingMode(SmoothingModeAntiAlias);
                g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
                Painter panel{g,hits,view};
                if(open){
                    panel.header();
                    if(help)panel.keys();else panel.controls();
                }else{
                    RectF bounds{0,0,width,40};
                    panel.box(bounds,0xe50a131e,10);
                    wstring message=L"Right-click for controls    \u00b7    F1 for key map";
                    if(view.id==light::scene){
                        double time=std::max(0,view.elapsedSeconds);
                        int passed=view.encounter>=0?view.encounter:light::tracked(time);
                        int next=std::min(passed+1,light::count-1);string name=sol::worlds[light::bodies[next]].name;
                        int eta=std::max(0,int(light::route().encounters[next]-time));
                        message=view.manual?L"Manual flight  \u00b7  Route paused":time>=light::seconds?L"6-hour voyage complete":
                            (view.paused?L"Paused":number(view.rate)+L" c")+L"  \u00b7  "+
                            (passed==light::count-1?L"Beyond Pluto":wstring(name.begin(),name.end())+L"  \u00b7  ETA "+timecode(eta));
                    }
                    panel.text(view.saved?L"Screenshot saved to captures":message,bounds,13,ink,StringAlignmentCenter,true);
                }
            }
            if(tw!=pw||th!=ph){
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
                glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,pw,ph,0,GL_BGRA,GL_UNSIGNED_BYTE,nullptr);
                tw=pw;th=ph;
            }
            glTexSubImage2D(GL_TEXTURE_2D,0,0,0,pw,ph,GL_BGRA,GL_UNSIGNED_BYTE,pixels.data());
            previous=view;
        }
        // Compatibility profile: draw only the panel rectangle after tone mapping.
        float l=2.f*margin/w-1,t=1-2.f*margin/h,b=t-2.f*ph/h,right=l+2.f*pw/w;
        glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_TEXTURE_2D);
        glBegin(GL_QUADS);
        glTexCoord2f(0,0);glVertex2f(l,t);
        glTexCoord2f(0,1);glVertex2f(l,b);
        glTexCoord2f(1,1);glVertex2f(right,b);
        glTexCoord2f(1,0);glVertex2f(right,t);
        glEnd();
        glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);
    }
};
}
