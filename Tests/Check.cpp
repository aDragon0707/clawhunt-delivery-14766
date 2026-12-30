#include "Cases.h"
#include "Replay.h"
#include <cstdio>
#include <cstring>
using namespace bay;

int main(int argc,char** argv){
    int count=0,errors=0;
    auto report=[&](const char* label,bool pass){
        std::printf("%s %s\n",pass?"PASS":"FAIL",label);
        ++count;if(!pass)++errors;
    };
    Cases(report);
    FILE* trace=nullptr;
    if(argc>1&&fopen_s(&trace,argv[1],"w"))return 2;
    if(trace)std::fprintf(trace,"tape,frame,keys,mode,fault,stage,ticks,metres,offset,speed,steering,traction,passed,lit,s1,s2,s3,s4,bank,bonus\n");
    for(int id=0;id<NumTapes;id++){
        Replay p;p.id=id; Race r;
        const Tape& t=Tapes[id];
        bool valid=t.count>=2&&t.data[0].frame==0;
        for(int i=1;i<t.count;i++)valid&=t.data[i].frame>t.data[i-1].frame&&t.data[i].keys<128;
        if(!valid){report("Invalid tape",false);continue;}
        while(!p.done()){
            bool keyframe=t.data[p.index+1].frame==p.frame;
            bool log=p.next(r);
            const auto& a=r.lap;const auto& c=r.car;
            if(trace&&(log||keyframe))
                std::fprintf(trace,"%s,%d,%u,%s,%s,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d,%d,%d,%d,%d,%d\n",
                    t.label,p.frame-1,p.mask(),Status(r.mode),Reason(r.fault),r.stage+1,a.ticks,c.s,c.x,c.v,c.steer,c.traction,
                    a.passed,a.lit,a.split[0],a.split[1],a.split[2],a.split[3],r.bank.ticks,r.bonus);
        }
        std::printf("tape=%s frames=%d changes=%d state=%s reason=%s ticks=%d bank=%d lights=%d pauses=%d resets=%d reversals=%d\n",
            t.label,p.frame,t.count-1,Status(r.mode),Reason(r.fault),r.lap.ticks,r.bank.ticks,r.lap.lit,p.pauses,p.resets,p.reverse);
        report(t.label,p.matches(r));
    }
    if(trace&&std::fclose(trace))return 3;
    std::printf("checks=%d failed=%d\n",count,errors);
    return errors?1:0;
}
