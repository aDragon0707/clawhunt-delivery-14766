#pragma once
#include "Layout.h"
namespace bay {
enum class Mode { Brief, Run, Hold, Lost, Transfer, Clear };
enum class Fault { None, Reverse, Miss, Order, Barrier, Limit, Slow, Accuracy, Both, Jump };
enum Key:unsigned { Gas=1, Brake=2, Left=4, Right=8, Enter=16, Pause=32, Reset=64 };
struct Car {
    double s=0,x=0,v=0,steer=0,yaw=0,side=0,traction=1;
    void step(unsigned keys,double mu){
        const double dirt=std::abs(x)>Road ? .44 : 1.;
        const double target=double(bool(keys&Right))-double(bool(keys&Left));
        steer+=(target-steer)*Step*(target==0?10.:6.);
        const double gas=(keys&Gas)?1.:0.;
        const double stop=(keys&Brake)?(v>0?18.:5.):0.;
        const double drag=(.00425*v*std::abs(v)+v*(dirt<1?.67:.043));
        v=Clip(v+Step*(gas*8.65*dirt-stop-drag),-7.,40.);
        const double demand=steer*(.065/(1.+.00165*v*v))*v;
        const double available=18.2*mu*dirt;
        traction=Clip(available/(std::abs(demand*v)+.0001),.27,1.);
        const double omega=demand*traction;
        const double ds=v*std::cos(yaw)*Step/(1.-Bend(s)*x);
        yaw=Clip(yaw+omega*Step-Bend(s)*ds,-1.23,1.23);
        side+=(v*std::sin(yaw)-side)*Step*(2.+10.*mu*dirt*traction);
        s+=ds; x+=side*Step;
    }
};
struct Lap {
    int ticks=0,passed=0,lit=0;
    int split[4]={};
    bool light[3]={};
    bool onTime=false,accurate=false;
};
struct Race {
    Course course{};
    Mode mode=Mode::Brief;
    Fault fault=Fault::None;
    int stage=0,bonus=0;
    Car car{};
    Lap lap{},bank{};
    int deadline() const{return (course.cutoff[stage]+(stage==1?bonus:0))*Hz;}
    void restart(){const auto keep=course; *this=Race{};course=keep;mode=Mode::Run;}
    void lose(Fault why){fault=why; mode=Mode::Lost;}
    // A directed, swept crossing. Only this function may credit a gate.
    void credit(int index,double offset,double speed){
        if(mode!=Mode::Run)return;
        if(index!=lap.passed||index<0||index>3){lose(Fault::Order);return;}
        if(speed<=0){lose(Fault::Reverse);return;}
        if(std::abs(offset)>Road){lose(Fault::Miss);return;}
        int elapsed=0;
        for(int i=0;i<index;i++)elapsed+=lap.split[i];
        lap.split[index]=lap.ticks-elapsed;
        ++lap.passed;
        if(index<3){
            lap.light[index]=(std::abs(offset)<=course.window[stage]&&speed>=18.);
            if(lap.light[index])++lap.lit;
        }else{
            lap.onTime=lap.ticks<=deadline(); lap.accurate=lap.lit==3;
            if(!lap.onTime||!lap.accurate){
                lose(lap.onTime?Fault::Accuracy:(lap.accurate?Fault::Slow:Fault::Both));
            }else if(stage==0){
                bank=lap; bonus=(deadline()-lap.ticks>=6*Hz)?course.reserve:0;
                mode=Mode::Transfer;
            }else mode=Mode::Clear;
        }
    }
    void sweep(double from,double x0){
        if(mode!=Mode::Run)return;
        // Even at the speed cap and innermost radius ds cannot reach 0.5 m.
        if(std::abs(car.s-from)>.5||std::abs(car.x-x0)>.5){lose(Fault::Jump);return;}
        if(car.s<from){
            if(from>=0&&car.s<0){lose(Fault::Reverse);return;}
            for(double line:Gates)if(from>=line&&car.s<line){lose(Fault::Reverse);return;}
        }
        for(int i=0;i<4&&mode==Mode::Run;i++)if(from<Gates[i]&&car.s>=Gates[i]){
            const double t=(Gates[i]-from)/(car.s-from);
            credit(i,x0+t*(car.x-x0),car.v);
        }
        if(mode==Mode::Run&&std::abs(car.x)>Verge)lose(Fault::Barrier);
        if(mode==Mode::Run&&lap.ticks>=100*Hz)lose(Fault::Limit);
    }
    // Enter, Pause and Reset are rising edges, all other keys are held.
    void step(unsigned keys){
        if(keys&Reset){restart();return;}
        if(keys&Enter){
            if(mode==Mode::Transfer){stage=1;lap=Lap{};car=Car{};mode=Mode::Run;return;}
            if(mode==Mode::Brief||mode==Mode::Lost||mode==Mode::Clear){restart();return;}
        }
        if(keys&Pause){
            if(mode==Mode::Hold){mode=Mode::Run;return;}
            if(mode==Mode::Run){mode=Mode::Hold;return;}
        }
        if(mode!=Mode::Run)return;
        ++lap.ticks;
        const double s=car.s,x=car.x;
        car.step(keys,course.grip[stage]);
        sweep(s,x);
    }
};
inline const char* Status(Mode m){
    static const char* const names[]={"BRIEF","RUN","HOLD","LOST","TRANSFER","CLEAR"};
    return names[int(m)];
}
inline const char* Reason(Fault f){
    static const char* const names[]={"NONE","REVERSE CROSSING","MISSED GATE","OUT OF ORDER","HIT BARRIER","TIME LIMIT","OVER PAR","LIGHTS MISSING","BOTH TARGETS MISSED","SKIPPED DISTANCE"};
    return names[int(f)];
}
} // namespace bay
