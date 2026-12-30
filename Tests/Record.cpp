// Offline fixture authoring only. The tests subsequently replay fixed input changes.
#include "Circuit.h"
#include <cstdio>
#include <vector>
using namespace bay;
struct Input {int tick; unsigned mask;};
static unsigned Drive(const Race& r,int scenario){
    const auto& c=r.car;
    double speed=r.stage?25.5:28.;
    if(scenario==2)speed=20.35;
    double aim=0.;
    if((scenario==1||scenario==4)&&c.s>220&&c.s<389){
        const double target=scenario==1?4.1:7.7;
        aim=target*Clip((c.s-220)/75.,0.,1.)*Clip((389.-c.s)/36.,0.,1.);
    }
    const double targetSteer=Bend(c.s+5.)*(1+.00165*c.v*c.v)/.065
        -.152*(c.x-aim)-3.6*c.yaw-.055*c.side;
    unsigned k=c.v<speed?unsigned(Gas):0u;
    if(targetSteer-c.steer>.10)k|=Right;
    if(targetSteer-c.steer<-.10)k|=Left;
    return k;
}
int main(){
    const char* names[]={"Victory","TimeOnly","LightsOnly","Interrupt","Miss","Crash"};
    for(int n=0;n<6;n++){
        Race r;
        int pauseAt=-1,resetAt=-1;
        std::vector<Input> changes;
        unsigned held=0;
        int frame=0;
        for(;frame<25000;frame++){
            unsigned k=0;
            if(frame==0||r.mode==Mode::Transfer)k=Enter;
            else if(n==3&&frame==1)k=Brake;
            else if(n==3&&frame==2)k=Enter;
            else if(n==3&&r.lap.passed==1&&pauseAt<0){pauseAt=frame;k=Pause;}
            else if(n==3&&r.mode==Mode::Hold)k=frame==pauseAt+240?unsigned(Pause):unsigned(Gas|Right);
            else if(n==3&&r.lap.passed==2){k=Reset;resetAt=frame;}
            else if(n==3&&resetAt>=0&&frame>resetAt+120)break;
            else if(r.mode==Mode::Lost||r.mode==Mode::Clear)break;
            else if(n==5)k=Gas;
            else if(frame%6==0||(held&112))k=Drive(r,n);
            else k=held;
            if(!frame||held!=k)changes.push_back({frame,k});
            held=k;
            int passed=r.lap.passed;
            r.step(k);
            if(r.lap.passed>passed)
                std::fprintf(stderr,"%s S%d G%d tick=%d x=%.2f v=%.2f\n",names[n],r.stage+1,r.lap.passed,r.lap.ticks,r.car.x,r.car.v);
        }
        std::fprintf(stderr,"%s %s %s frames=%d distance=%.2f lights=%d\n",names[n],Status(r.mode),Reason(r.fault),frame,r.car.s,r.lap.lit);
        std::printf("inline constexpr Event %s[]={\n",names[n]);
        int column=0;
        for(auto p:changes){std::printf("{%d,%u},",p.tick,p.mask);if(++column%9==0)std::puts("");}
        std::printf("\n{%d,0}};\n",frame);
    }
}
