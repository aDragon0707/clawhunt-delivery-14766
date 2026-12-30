#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "Session.h"
#include <vector>
#include <chrono>

static bay::Session Game;
static std::vector<bay::Ink> Frame(bay::Width*bay::Height);
static unsigned Holds=0,Edges=0;
static LRESULT CALLBACK Handle(HWND window,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_DESTROY){PostQuitMessage(0);return 0;}
    if(msg==WM_ERASEBKGND)return 1;
    if(msg==WM_KILLFOCUS){
        Holds=Edges=0;
        if(!Game.demo&&Game.race.mode==bay::Mode::Run)Edges=bay::Pause;
    }
    if(msg==WM_KEYDOWN||msg==WM_KEYUP){
        bool press=msg==WM_KEYDOWN;
        unsigned key=0;
        switch(w){
        case 'W':key=bay::Gas;break;case 'S':key=bay::Brake;break;
        case 'A':key=bay::Left;break;case 'D':key=bay::Right;break;
        case VK_RETURN:key=bay::Enter;break;case 'P':key=bay::Pause;break;
        case 'R':key=bay::Reset;break;case 'T':key=128;break;
        case VK_ESCAPE:if(press)DestroyWindow(window);return 0;
        }
        if(key<16){if(press)Holds|=key;else Holds&=~key;}
        else if(press&&!(l&(1L<<30)))Edges|=key;
        return 0;
    }
    if(msg==WM_PAINT){
        PAINTSTRUCT ps{};HDC dc=BeginPaint(window,&ps);
        RECT rect{};GetClientRect(window,&rect);
        const int width=(std::min)(int(rect.right),int(rect.bottom)*16/9),height=width*9/16;
        BITMAPINFO bi{};auto& h=bi.bmiHeader;
        h.biSize=sizeof(h);h.biWidth=bay::Width;h.biHeight=-bay::Height;h.biPlanes=1;h.biBitCount=32;h.biCompression=BI_RGB;
        FillRect(dc,&rect,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        StretchDIBits(dc,(rect.right-width)/2,(rect.bottom-height)/2,width,height,0,0,bay::Width,bay::Height,Frame.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
        EndPaint(window,&ps);return 0;
    }
    return DefWindowProcW(window,msg,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){
    WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=Handle;
    wc.lpszClassName=L"BayLightLocal";wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    if(!RegisterClassW(&wc))return 1;
    HWND window=CreateWindowW(wc.lpszClassName,L"Bay Light  /  C++ practice player",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1080,648,nullptr,nullptr,instance,nullptr);
    if(!window)return 2;
    ShowWindow(window,show);
    using Clock=std::chrono::steady_clock;
    auto previous=Clock::now();
    for(;;){
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT)return 0;
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        const auto now=Clock::now();
        double dt=std::chrono::duration<double>(now-previous).count();
        if(dt<.016){Sleep(1);continue;}
        Game.tick(dt,Holds,Edges);Edges=0;previous=now;
        if(!IsIconic(window)){Game.paint(Frame.data());InvalidateRect(window,nullptr,FALSE);UpdateWindow(window);}
        else Sleep(32);
    }
}
