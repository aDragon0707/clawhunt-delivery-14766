#pragma once
#include "Display.h"
#include "Replay.h"
namespace bay {
struct Session {
    Race race;
    Circuit route;
    Replay replay;
    bool demo=false;
    double acc=0.;
    unsigned latch=0,keys=0;
    void startTape(int id){
        auto course=race.course;race=Race{};race.course=course;
        replay=Replay{};replay.id=id;demo=true;acc=0;latch=0;keys=0;
    }
    void tick(double dt,unsigned holds,unsigned edges){
        if(edges&128)startTape(0);
        if(edges&Reset||(demo&&replay.done()&&(edges&Enter)))demo=false;
        latch|=edges&112;
        acc+=Clip(dt,0.,.25);
        while(acc+1.e-10>=Step){
            acc-=Step;
            if(demo){if(!replay.done())replay.next(race);keys=replay.mask();}
            else{keys=holds|latch;race.step(keys);}
            latch=0;
        }
    }
    void paint(Ink* pixels)const{Paint(pixels,route,race,keys,demo);}
};
} // namespace bay
