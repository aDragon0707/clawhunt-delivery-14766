#include "Session.h"
#include <vector>
#include <cstdio>
using namespace bay;
static int errors=0;
static void capture(const char* dest,const char* label,const Session& session){
    char path[512]{};std::snprintf(path,sizeof(path),"%s/%s.bmp",dest,label);
    std::vector<Ink> pixels(Width*Height);
    session.paint(pixels.data());
    unsigned sum=2166136261u;
    int gaps=0;
    for(Ink pixel:pixels){sum=(sum^pixel)*16777619u;if(!(pixel>>24))++gaps;}
    FILE* out=nullptr;
    if(fopen_s(&out,path,"wb")){++errors;return;}
    const int header[]={54+Width*Height*4,0,54,40,Width,-Height,32*65536+1,0,Width*Height*4,0,0,0,0};
    std::fwrite("BM",1,2,out);std::fwrite(header,1,52,out);
    if(std::fwrite(pixels.data(),4,pixels.size(),out)!=pixels.size())++errors;
    if(std::fclose(out)||gaps)++errors;
    std::printf("frame=%s mode=%s tick=%d pixels=%08x unpainted=%d\n",label,Status(session.race.mode),session.race.lap.ticks,sum,gaps);
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    Session s;capture(argv[1],"Start",s);
    s.tick(.002,0,Enter);s.tick(.007,Gas,0);
    if(s.race.mode!=Mode::Run||s.race.lap.ticks)++errors;
    for(int id=0;id<NumTapes;id++){
        s.startTape(id);
        while(!s.replay.done()){
            s.tick(1./60.,0,0);
            if(!id&&s.replay.frame==240)capture(argv[1],"Coast",s);
            if(!id&&s.replay.frame==1580)capture(argv[1],"Gate",s);
            if(!id&&s.replay.frame==6414)capture(argv[1],"Transfer",s);
            if(!id&&s.replay.frame==6580)capture(argv[1],"Rain",s);
            if(id==3&&s.replay.frame==1820)capture(argv[1],"Pause",s);
        }
        if(!s.replay.matches(s.race))++errors;
        if(id<=2)capture(argv[1],Tapes[id].label,s);
    }
    for(int hz:{24,30,60,90,144}){
        s.startTape(0);
        for(int i=0;i<hz*115&&!s.replay.done();i++)s.tick(1./hz,0,0);
        const bool ok=s.replay.matches(s.race);
        std::printf("clock=%d fps final=%s %s\n",hz,Status(s.race.mode),ok?"PASS":"FAIL");
        if(!ok)++errors;
    }
    std::printf("errors=%d\n",errors);
    return errors?1:0;
}
