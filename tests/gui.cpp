#define VOYAGE_GUI
#include "../gui.h"
#include <cassert>

// Use the actual layout/hit regions without sending input to a user's desktop.
void testPanel(float scale){
    gui::Overlay panel;
    panel.scale=scale;
    gui::View view{2,123,1,0,0,1.,0.,false,false};
    Gdiplus::Bitmap bitmap(gui::width,gui::height,PixelFormat32bppPARGB);
    Gdiplus::Graphics g(&bitmap);
    gui::Painter paint{g,panel.hits,view};
    paint.header();
    paint.controls();
    auto at=[&](int x,int y){
        return MAKELPARAM(panel.margin+int(x*scale),panel.margin+int(y*scale));
    };
    auto click=[&](int x,int y){
        panel.command=0;
        panel.mouse(nullptr,WM_LBUTTONDOWN,at(x,y));
        panel.mouse(nullptr,WM_LBUTTONUP,at(x,y));
        return panel.command;
    };
    for(int i=0;i<5;i++)assert(click(99,139+i*32)=='1'+i);
    assert(click(60,360)==VK_SPACE);
    assert(click(162,360)=='M');
    assert(click(265,360)==VK_F12);
    assert(click(220,430)=='Q');
    assert(click(166,464)==VK_OEM_4 && click(293,464)==VK_OEM_6);
    assert(click(166,500)==VK_OEM_MINUS && click(293,500)==VK_OEM_PLUS);
    assert(click(220,535)=='G' && click(220,570)=='T');
    assert(click(260,600)==VK_ESCAPE);
    assert(click(264,26)==VK_TAB && click(450,26)==VK_TAB);
    assert(click(226,70)==VK_F1);
    assert(click(160,109)=='6' && click(264,109)=='7');
    for(int i=0;i<sol::count;i++){
        view.id=countScenes+i;
        panel.hits.clear();
        paint.header();
        paint.controls();
        assert(click(55,109)=='1');
        assert(click(35,140)==VK_PRIOR && click(288,140)==VK_NEXT);
        assert(click(53+99*(i%3),175+31*((i%9)/3))==gui::selectBody+i);
        for(int group=0;group<3;group++)
            assert(click(50+99*group,270)==gui::selectBody+9*group);
    }
    view.id=light::scene;view.elapsedSeconds=500;panel.hits.clear();paint.controls();
    assert(click(55,109)=='1' && click(160,109)=='6' && click(264,109)=='7');
    for(int i=1;i<light::count;i++)
        assert(click(53+99*((i-1)%3),175+31*((i-1)/3))==gui::selectEncounter+i);
    assert(click(50,270)=='7' && click(155,270)=='R' && click(264,270)==gui::normalLightSpeed);
    assert(gui::timecode(21600)==L"6:00:00");

    panel.mouse(nullptr,WM_LBUTTONDOWN,at(164,324));
    assert(panel.dragging && std::abs(panel.seekTo-.5)<.01);
    panel.mouse(nullptr,WM_MOUSEMOVE,at(0,324));
    assert(panel.seekTo==0.);
    panel.mouse(nullptr,WM_LBUTTONUP,at(400,324));
    assert(!panel.dragging && panel.seekTo==1.);

    panel.setManual(true);
    assert(!panel.open);
    panel.toggle(true);
    assert(panel.open && panel.help);
    panel.hits.clear();
    view.help=true;
    paint.header();
    paint.keys();
    assert(click(65,70)==VK_F1 && click(65,360)==0);
    panel.toggle(true);
    assert(panel.open && !panel.help);
    panel.mouse(nullptr,WM_RBUTTONDOWN,0);
    assert(panel.command==VK_TAB);
    panel.toggle(false);
    assert(!panel.open && click(120,150)==VK_TAB);
    panel.setManual(false);
    assert(panel.open);
}

int main(){
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token;
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok)return 1;
    for(float scale:{.8f,1.f,1.25f,1.5f,2.f})testPanel(scale);
    Gdiplus::GdiplusShutdown(token);
    std::cout<<"GUI checks passed.\n";
}
