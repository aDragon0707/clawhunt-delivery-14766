// This translation unit must compile with only the Starter include path.
#include "Session.h"
#include <vector>
#include <cstdio>
int main(int argc,char** argv){
    bay::Session game;
    std::vector<bay::Ink> pixels(bay::Width*bay::Height);
    game.tick(.125,1,16);
    bool weather=game.pose.wet&&game.pose.s==4;
    game.tick(.125,8,0);
    bool lateral=game.pose.x==1;
    game.tick(.125,0,64);
    bool home=!game.pose.wet&&game.pose.s==0&&game.pose.x==0;
    game.tick(.125,2,0);
    bool wrap=game.pose.s==1436;
    game.tick(.125,0,64);
    game.paint(pixels.data());
    bool full=true;
    for(auto pixel:pixels)if((pixel>>24)!=255)full=false;
    std::printf("survey weather=%d offset=%d reset=%d wrap=%d opaque=%d\n",weather,lateral,home,wrap,full);
    if(argc==2){
        using namespace bay;
        FILE* fp=nullptr;
        if(fopen_s(&fp,argv[1],"wb"))return 2;
        const int bytes=Width*Height*4;
        const int hdr[]={54+bytes,0,54,40,Width,-Height,32*65536+1,0,bytes,0,0,0,0};
        std::fwrite("BM",1,2,fp);std::fwrite(hdr,1,52,fp);std::fwrite(pixels.data(),1,bytes,fp);
        if(std::fclose(fp))return 3;
    }
    return weather&&lateral&&home&&wrap&&full?0:1;
}
