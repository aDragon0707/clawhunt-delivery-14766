#pragma once
#include "Circuit.h"

namespace bay {
inline Race Sample(int finish,double first=0,double speed=23.){
    Race r; r.step(Enter);
    for(int i=0;i<4;i++){
        r.lap.ticks=(i+1)*finish/4;
        r.car={Gates[i],i==0?first:0.,speed};
        r.sweep(r.car.s-.12,r.car.x);
    }
    return r;
}
template<class Report> void Cases(Report report){
    Circuit map;
    report("C01.closed",std::hypot(map.line.back().x,map.line.back().y)<1e-8);
    Car a,b; a.v=b.v=29;
    for(int i=0;i<36;i++){a.step(Right,1.);b.step(Left,1.);}
    report("C02.steering",a.steer>.8&&b.steer<-.8&&a.yaw>b.yaw&&a.x>b.x);
    const double before=a.steer;
    a.step(0,1.);report("C02.return",a.steer<before&&a.steer>0);
    a=Car{};a.v=36;b=a;
    for(int i=0;i<42;i++){a.step(Right,1.);b.step(Right,.73);}
    report("C03.grip",b.traction<a.traction&&b.yaw<a.yaw&&b.x<a.x);
    a=Car{};a.v=25;b=a;b.x=7;
    for(int i=0;i<24;i++){a.step(Gas,1.);b.step(Gas,1.);}
    report("C03.gravel",b.v<a.v&&b.v<25);
    const double old=a.v;a.step(Brake,1.);report("C03.brake",a.v<old);
    Race r; r.step(Gas);report("C04.brief",r.lap.ticks==0&&r.car.s==0);
    r.step(Enter);for(int i=0;i<100;i++)r.step(Gas);
    const Car parked=r.car;
    r.step(Pause);for(int i=0;i<600;i++)r.step(Gas|Right);
    report("C04.freeze",r.mode==Mode::Hold&&r.car.s==parked.s&&r.car.v==parked.v&&r.car.x==parked.x&&r.lap.ticks==100);
    r.step(Pause);r.step(Gas);report("C04.resume",r.lap.ticks==101&&r.car.s>parked.s);
    r.step(Reset); r.step(Brake);report("C05.reverseStart",r.fault==Fault::Reverse&&r.lap.passed==0);
    r.step(Enter);report("C05.retry",r.mode==Mode::Run&&r.lap.ticks==0&&r.fault==Fault::None);
    r.car={345.05,6.14,22};r.sweep(344.85,6.02);
    report("C05.miss",r.fault==Fault::Miss&&r.lap.passed==0);
    r.step(Reset);r.car={345.1,6.11,20};r.sweep(344.9,5.87);
    report("C05.interpolation",r.lap.passed==1&&r.lap.lit==0);
    r.car.s=344.96;r.car.v=-2;r.sweep(345.1,r.car.x);
    report("C05.reverseGate",r.fault==Fault::Reverse&&r.bank.passed==0);
    r.step(Reset);r.car={716,0,20};r.sweep(715.91,0);
    report("C05.order",r.fault==Fault::Order&&r.lap.passed==0);
    r.step(Reset);r.car={1440,0,31};r.sweep(1439.8,0);
    report("C05.noFinish",r.fault==Fault::Order&&!r.lap.onTime);
    r.step(Reset);r.car={1440,0,32};r.sweep(0,0);
    report("C05.shortcut",r.fault==Fault::Jump&&r.lap.passed==0);
    r.step(Reset);r.car={72,9.51,20};r.sweep(71.9,9.45);
    report("C05.barrier",r.fault==Fault::Barrier);
    r.step(Reset);r.lap.ticks=100*Hz-1;r.step(0);
    report("C05.limit",r.fault==Fault::Limit);
    r=Sample(66*Hz,2.8001);
    report("C06.timeOnly",r.mode==Mode::Lost&&r.lap.onTime&&!r.lap.accurate&&r.fault==Fault::Accuracy&&r.bank.ticks==0);
    r=Sample(66*Hz+1);
    report("C06.lightsOnly",r.mode==Mode::Lost&&!r.lap.onTime&&r.lap.accurate&&r.fault==Fault::Slow&&r.bank.ticks==0);
    r=Sample(66*Hz+1,0,17.999);
    report("C06.neither",r.mode==Mode::Lost&&r.fault==Fault::Both);
    r=Sample(66*Hz,2.8,18.);
    report("C06.bothInclusive",r.mode==Mode::Transfer&&r.lap.lit==3&&r.bank.ticks==66*Hz&&r.bonus==0);
    r=Sample(7201);report("C07.noBonus",r.bonus==0);
    r=Sample(7200);report("C07.bonus",r.bonus==3&&r.mode==Mode::Transfer);
    report("C07.duskDeadline",r.deadline()==66*Hz&&r.bank.onTime&&r.bonus==3);
    report("C07.split",r.lap.split[0]==1800&&r.lap.split[1]==1800&&r.lap.split[2]==1800&&r.lap.split[3]==1800);
    r.step(Enter);report("C07.transfer",r.stage==1&&r.lap.ticks==0&&r.lap.passed==0&&r.deadline()==73*Hz&&r.bank.lit==3);
    Race late=r;
    for(int i=0;i<4;i++){late.lap.ticks=(i+1)*2190+1;late.credit(i,0,23);}
    report("C07.wetDeadline",late.mode==Mode::Lost&&late.fault==Fault::Slow);
    for(int i=0;i<4;i++){r.lap.ticks=(i+1)*2190;r.credit(i,2.35,18);}
    report("C07.clear",r.mode==Mode::Clear&&r.bank.ticks==7200&&r.lap.ticks==8760);
    r.step(Reset|Enter|Gas);report("C08.clean",r.mode==Mode::Run&&r.stage==0&&r.bonus==0&&r.bank.ticks==0&&r.lap.passed==0&&r.lap.ticks==0&&r.car.v==0&&r.car.s==0);
    r=Sample(6840);r.step(Enter);r.step(Brake);r.step(Enter);
    report("C08.retryAll",r.stage==0&&r.bank.passed==0&&r.lap.ticks==0&&r.bonus==0);
    r=Sample(6840);r.step(Reset);
    report("C08.finishReset",r.bank.passed==0&&r.lap.lit==0&&r.lap.split[3]==0);
    Race wet=Sample(6600);wet.step(Enter);
    for(int j=0;j<4;j++){wet.lap.ticks=(j+1)*1700;wet.credit(j,j==2?2.351:0.,25);}
    report("C07.wetAccuracy",wet.mode==Mode::Lost&&wet.lap.lit==2&&wet.fault==Fault::Accuracy);
    r.step(Pause);r.step(Reset);
    report("C08.pauseReset",r.mode==Mode::Run&&r.fault==Fault::None&&r.lap.ticks==0);
    r.step(Reset);r.car={344.94,0,20};r.step(Gas);
    report("C08.sweepOnce",r.lap.passed==1&&r.lap.split[0]==1);
    r.step(Gas);r.step(Reset);r.step(Gas);
    report("C08.postGate",r.lap.lit==0&&r.lap.ticks==1&&r.lap.split[0]==0&&r.car.s<.01);
    r=Sample(7133);
    report("C07.unevenSplits",r.lap.split[0]==1783&&r.lap.split[1]==1783&&r.lap.split[2]==1783&&r.lap.split[3]==1784);
    r.step(Reset);r.car={344.96,6.,24.};r.step(Gas);
    report("C05.edge",r.lap.passed==1&&r.lap.lit==0&&r.fault==Fault::None);
}
}
