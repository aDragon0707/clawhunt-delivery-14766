#pragma once
#include "Scene.h"
namespace bay {
// Asset tour only. The candidate supplies vehicle motion, timing and race rules.
struct Session {
    Circuit route;
    Course settings;
    Pose pose;
    void tick(double dt,unsigned buttons,unsigned edges){
        if(edges&64)pose=Pose{};
        if(edges&16)pose.wet=!pose.wet;
        pose.aperture=settings.window[pose.wet?1:0];
        const double ds=32.*Clip(dt,0.,.2);
        pose.s=std::fmod(pose.s+ds*(int(bool(buttons&1))-int(bool(buttons&2)))+Length,Length);
        pose.x=Clip(pose.x+ds*.25*(int(bool(buttons&8))-int(bool(buttons&4))),-6.,6.);
        pose.ticks+=int(Clip(dt,0.,.2)*120+.5);
    }
    void paint(Ink* pixels) const{
        Scene g(pixels,route,pose);
        g.paint();
        g.tag(24,24,438,73,Dark);
        g.label(44,36,"BAY LIGHT  /  ASSET TOUR",2,Aqua);
        g.text(44,64,2,Pale,"%04d M   OFFSET %+.1f   %s",int(pose.s),pose.x,pose.wet?"RAIN":"DUSK");
        g.box(0,465,960,75,Dark);
        g.label(32,480,"W S  SCRUB TRACK     A D  MOVE CAMERA     ENTER  WEATHER     R  HOME",2,Pale);
        g.label(32,511,"STARTER    /    BUILD YOUR VEHICLE AND TIMING SYSTEM HERE",2,Gold);
    }
};
} // namespace bay
