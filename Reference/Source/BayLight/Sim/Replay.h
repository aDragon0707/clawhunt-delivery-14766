#pragma once
#include "Circuit.h"

namespace bay {
struct Event { int frame;unsigned keys; };
#include "Inputs.inl"
struct Tape {const char* label; const Event* data; int count;};
template<int N> constexpr Tape MakeTape(const char* label,const Event (&events)[N]){
    return {label,events,N};
}
inline constexpr Tape Tapes[]={
    MakeTape("Victory",Victory),MakeTape("TimeOnly",TimeOnly),MakeTape("LightsOnly",LightsOnly),
    MakeTape("Interrupt",Interrupt),MakeTape("Miss",Miss),MakeTape("Crash",Crash)};
inline constexpr int NumTapes=int(sizeof(Tapes)/sizeof(Tapes[0]));
struct Replay {
    int id=0,frame=0,index=0,pauses=0,reverse=0,resets=0,transfers=0;
    bool integrity=true;
    bool done() const{const Tape& t=Tapes[id];return frame>=t.data[t.count-1].frame;}
    unsigned mask()const{return Tapes[id].data[index].keys;}
    bool next(Race& r){
        const Tape& t=Tapes[id];
        if(done())return false;
        while(index+1<t.count&&frame>=t.data[index+1].frame)++index;
        const unsigned k=mask();
        const int ticks=r.lap.ticks;
        const double distance=r.car.s;
        Mode state=r.mode;
        const int passed=r.lap.passed;
        r.step(k);
        if(state!=Mode::Hold&&r.mode==Mode::Hold)++pauses;
        if(state==Mode::Hold)integrity&=(ticks==r.lap.ticks&&distance==r.car.s);
        if(state!=Mode::Lost&&r.fault==Fault::Reverse)++reverse;
        if(k&Reset){
            ++resets;
            integrity&=passed==2&&r.bank.ticks==0&&r.lap.ticks==0&&r.lap.passed==0&&r.stage==0&&r.car.s==0;
        }
        if(state!=Mode::Transfer&&r.mode==Mode::Transfer)++transfers;
        ++frame;
        return frame==1||frame%120==0||state!=r.mode||passed!=r.lap.passed||done();
    }
    bool matches(const Race& r) const{
        if(!integrity||!done()||(id!=0&&transfers))return false;
        switch(id){
        case 0:return transfers==1&&r.mode==Mode::Clear&&r.stage==1&&r.bank.lit==3&&r.lap.lit==3&&r.bank.ticks==6413&&r.lap.ticks==6983&&r.bonus==3;
        case 1:return r.mode==Mode::Lost&&r.fault==Fault::Accuracy&&r.lap.lit==2&&r.lap.ticks==6410;
        case 2:return r.mode==Mode::Lost&&r.fault==Fault::Slow&&r.lap.lit==3&&r.lap.ticks==8623;
        case 3:return r.mode==Mode::Run&&r.stage==0&&pauses==1&&reverse==1&&resets==1&&r.lap.ticks==120&&r.lap.passed==0&&r.bank.ticks==0;
        case 4:return r.fault==Fault::Miss&&r.lap.passed==0;
        case 5:return r.fault==Fault::Barrier&&r.lap.passed==0;
        default:return false;
        }
    }
};
}
