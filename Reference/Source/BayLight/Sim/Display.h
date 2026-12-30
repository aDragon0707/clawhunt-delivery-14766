#pragma once
#include "Scene.h"
#include "Circuit.h"
namespace bay {
inline void Paint(Ink* pixels,const Circuit& track,const Race& r,unsigned buttons,bool tape=false){
    const auto& c=r.car;
    const auto& lap=r.lap;
    const bool wet=r.stage==1;
    Scene g(pixels,track,{c.s,c.x,c.yaw,c.steer,wet,bool(buttons&Brake),lap.ticks,r.course.window[r.stage]});
    g.paint();
    if(r.mode==Mode::Brief){
        g.tag(30,35,393,136,Dark);
        g.label(52,54,"COASTAL  /  TIME TRIAL",2,Aqua);
        g.label(50,82,"BAY",10,Pale);g.label(236,82,"LIGHT",6,Gold);
        g.label(238,134,"SERIES   01 / 02",1,Aqua);
        g.tag(34,184,338,154,Navy);
        g.text(52,201,2,Gold,"01  DUSK     %d SEC",r.course.cutoff[0]);
        g.text(52,225,2,Pale,"02  RAIN     %d SEC",r.course.cutoff[1]);
        g.label(52,257,"LIGHT ALL 3 GATES",2,Aqua);
        g.label(52,280,"CROSS THE MINT STRIP",2,Pale);
        g.label(52,303,"AT 65 KM/H OR MORE",2,Pale);
        g.tag(34,356,317,52,Gold);g.label(56,372,"ENTER  >  RACE",3,Dark);
        g.box(0,465,960,75,Dark);
        g.label(42,480,"W  GAS     S  BRAKE / REVERSE     A D  STEER     P  PAUSE     R  RESET",2,Pale);
        g.text(42,510,2,Aqua,"T  WATCH A CLEAR RUN       /       %d SEC OR LESS FOR %d SEC RAIN BONUS",r.course.cutoff[0]-6,r.course.reserve);
        return;
    }
    auto marks=[&](int x,int y,const Lap& l){
        for(int j=0;j<3;j++){
            Ink color=l.light[j]?Aqua:(l.passed>j?Red:0x4e6680);
            g.tag(x+j*40,y,34,21,color);g.text(x+11+j*40,y+4,2,Dark,"%d",j+1);
        }
    };
    g.tag(16,14,246,69,Dark);
    g.label(34,26,wet?"02 / RAIN":"01 / DUSK",2,wet?Aqua:Gold);
    marks(29,51,lap);
    g.text(159,55,2,Pale,"%d/3 LIT",lap.lit);
    g.tag(321,14,318,69,Dark);
    g.text(343,26,4,lap.ticks>r.deadline()?Red:Pale,"%05.2f",lap.ticks*Step);
    g.text(483,34,2,Gold,"/ %d SEC",r.deadline()/Hz);
    g.box(342,66,270,5,0x405573);
    g.box(342,66,int(270*Clip(c.s/Length,0,1)),5,Aqua);
    for(double s:Gates)g.box(341+int(s/Length*270),62,3,12,Gold);
    g.tag(696,14,248,69,Dark);
    int next=(std::min)(lap.passed,3);
    g.label(715,27,next==3?"FINISH":"NEXT GATE",2,Aqua);
    g.text(715,53,2,Pale,"%04d M",int(std::ceil((std::max)(0.,Gates[next]-c.s))));
    // The route is drawn with a single scale on both axes.
    double x0=0,x1=0,y0=0,y1=0;
    for(auto a:track.line){
        x0=(std::min)(x0,a.x);x1=(std::max)(x1,a.x);
        y0=(std::min)(y0,a.y);y1=(std::max)(y1,a.y);
    }
    auto dot=[&](XY a,Ink color,int radius){
        const double scale=67/(std::max)(x1-x0,y1-y0);
        g.disk(889+int((a.x-(x0+x1)*.5)*scale),48-int((a.y-(y0+y1)*.5)*scale),radius,color);
    };
    for(int i=0;i<1440;i+=8)dot(track.line[i],0x87a4be,1);
    for(double s:Gates)dot(track.at(s),Gold,3);
    dot(track.at(c.s),Aqua,4);
    if(lap.passed>0){
        g.tag(17,90,190,31,Dark);
        g.text(34,98,2,lap.passed<4&&!lap.light[lap.passed-1]?Red:Aqua,"S%d   %05.2f S",lap.passed,lap.split[lap.passed-1]*Step);
    }
    g.box(0,455,960,85,Dark);
    g.text(32,475,6,Pale,"%03d",int(std::round(std::abs(c.v)*3.6)));
    g.label(151,500,"KM/H",2,Aqua);
    g.label(238,472,"GRIP",2,Pale);
    double grip=c.traction*r.course.grip[r.stage]*(std::abs(c.x)>Road?.44:1.);
    g.box(238,500,147,9,Navy);g.box(238,500,int(147*grip),9,grip<.64?Red:Aqua);
    g.text(322,472,2,Gold,"%d%%",int(100*grip));
    g.label(428,472,"STEER",2,Pale);
    g.box(428,502,126,4,0x476682);g.box(489,497,4,14,Pale);g.box(486+int(59*c.steer),495,10,17,Gold);
    g.label(605,472,tape?"REPLAY  /  R TO DRIVE":(std::abs(c.x)>Road?"GRAVEL - RETURN NOW":(next==3?"FINISH STRAIGHT":"MINT ZONE  /  65 KM/H")),2,Gold);
    g.text(605,501,2,std::abs(c.x)>r.course.window[r.stage]?Red:Aqua,"OFFSET %+.1f M  /  +-%g",c.x,r.course.window[r.stage]);
    if(r.mode==Mode::Run)return;
    if(r.mode==Mode::Hold){
        g.tag(281,187,398,121,Dark);g.label(365,207,"PAUSED",6,Gold);
        g.label(310,270,"P  RESUME   /   R  RESTART",2,Pale);return;
    }
    const bool fail=r.mode==Mode::Lost;
    const bool win=r.mode==Mode::Clear;
    Ink accent=fail?Red:Aqua;
    g.tag(181,116,598,300,Dark);
    g.box(211,139,110,5,accent);
    g.label(211,161,fail?Reason(r.fault):(win?"BAY LIGHT  /  CLEAR":"DUSK  /  COMPLETE"),3,accent);
    g.text(211,206,2,Pale,"GATES %d/4    LIT %d/3    TIME %.2f / %d",lap.passed,lap.lit,lap.ticks*Step,r.deadline()/Hz);
    for(int j=0;j<4;j++){
        int xx=211+135*j;
        g.text(xx,246,2,Gold,"S%d",j+1);
        if(j<lap.passed)g.text(xx,268,2,Pale,"%05.2f",lap.split[j]*Step);
        else g.label(xx,268,"--.--",2,Pale);
    }
    if(fail)g.label(211,312,"RUN VOID   /   ALL STAGES RESET ON RETRY",2,Red);
    else if(win)g.text(211,312,2,Aqua,"DUSK %.2f    RAIN %.2f    TOTAL %.2f",r.bank.ticks*Step,lap.ticks*Step,(r.bank.ticks+lap.ticks)*Step);
    else g.text(211,312,2,Aqua,"RAIN  /  %d%% GRIP    TIME BONUS +%d SEC",int(r.course.grip[1]*100),r.bonus);
    g.tag(203,352,525,43,Gold);
    g.label(223,365,fail?"ENTER  >  RETRY FROM DUSK":(win?"ENTER  >  NEW RUN":"ENTER  >  RAIN STAGE"),2,Dark);
}
} // namespace bay
