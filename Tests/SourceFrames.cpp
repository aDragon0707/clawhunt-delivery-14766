// Independent reconstruction from session inputs. This program never reads image files.
#include "Session.h"
#include <cstdio>
#include <vector>
#include <cstdlib>
using namespace bay;
static unsigned outputs=0;
static void dump(const char* name, const Session& s) {
    std::vector<Ink> frame(Width*Height);
    s.paint(frame.data());
    char path[150]{};
    std::snprintf(path,sizeof(path),"Local/Art/%s.bgra",name);
    FILE* out=nullptr;
    if(fopen_s(&out,path,"wb")!=0)std::exit(3);
    const auto written=std::fwrite(frame.data(),sizeof(Ink),frame.size(),out);
    if(std::fclose(out)||written!=frame.size())std::exit(4);
    ++outputs;
}
#ifdef BAY_TOUR
int main(){
    Session s;
    const float dt=1.f/120.f;
    for(int frame=0;frame<=70;++frame){
        s.tick(dt,(frame>=20&&frame<50)?9:0,frame==20?16:frame==65?64:0);
        if(frame==16)dump("Survey16",s);
        if(frame==54)dump("Survey54",s);
        if(frame==70)dump("Survey70",s);
    }
    return outputs==3?0:1;
}
#else
static void input(Session& s,unsigned key){
    s.tick(1.f/120.f,key&15u,key&112u);
}
static void recorded(){
    Session s;
    dump("Brief",s);
    for(int id: {0,3}){
        const auto& tape=Tapes[id];
        int cursor=0;
        const int total=tape.data[tape.count-1].frame;
        for(int frame=0;frame<total;frame++){
            while(cursor+1<tape.count && tape.data[cursor+1].frame<=frame)++cursor;
            unsigned key=tape.data[cursor].keys;
            input(s,key);
            if(id==0){
                if(frame==1579)dump("Gate",s);
                if(frame==6413)dump("Transfer",s);
                if(frame==6579)dump("Rain",s);
                if(frame==total-1)dump("Victory",s);
            }else{
                if(frame==1)dump("Reverse",s);
                if(frame==1820)dump("Pause",s);
                if(key&Reset)dump("Reset",s);
            }
        }
        for(int k=0;k<12;++k)input(s,0);
    }
}
static bool observer(){
    Session s;
    FILE* in=nullptr;
    if(fopen_s(&in,"Evidence/UE/Trial.csv","r")!=0)return false;
    int expected=0;
    char line[512]{};
    bool ok=std::fgets(line,sizeof line,in)!=nullptr;
    while(ok&&std::fgets(line,sizeof line,in)){
        unsigned mask=0;
        int index=0,duration=0;
        if(sscanf_s(line,"%d,%u,%d,",&index,&mask,&duration)!=3 ||
            index!=expected++||mask>127||duration<1||duration>1200||index>43){
            ok=false;
            break;
        }
        for(int i=0;i<duration;++i)input(s,i==0?mask:mask&15u);
        switch(index){
            case 5:dump("TrialGravel",s);break;
            case 6:dump("TrialBarrier",s);break;
            case 9:dump("TrialTurn",s);break;
            case 38:dump("TrialGate",s);break;
            case 40:dump("TrialHold",s);break;
            case 42:dump("TrialBrake",s);break;
            case 43:dump("TrialReset",s);break;
        }
    }
    ok=ok&&!std::ferror(in)&&expected==44;
    std::fclose(in);
    return ok;
}
int main(){
    recorded();
    return observer()&&outputs==15?0:1;
}
#endif
