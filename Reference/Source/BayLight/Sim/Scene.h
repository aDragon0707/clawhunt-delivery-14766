#pragma once
#include "Raster.h"
namespace bay {
struct Pose {
    double s=0,x=0,yaw=0,steer=0;
    bool wet=false,braking=false;
    int ticks=0;
    double aperture=2.8;
};
struct Scene:Raster {
    const Circuit& map;
    Pose pose;
    XY base;
    double view,si,co;
    Scene(Ink* pixels,const Circuit& route,Pose p):Raster{pixels},map(route),pose(p){
        base=map.at(p.s,p.x);
        view=Bearing(p.s)+Clip(p.yaw*.55,-.48,.48);
        si=std::sin(view);co=std::cos(view);
    }
    struct Slice {
        double x,y,k;
        Pt pt(double d,double h=0) const{return {int(x+k*d),int(y-k*h)};}
    };
    Slice project(double s,double off=0) const{
        const XY p=map.at(s,off);
        const double u=(p.x-base.x)*co-(p.y-base.y)*si;
        const double z=(p.x-base.x)*si+(p.y-base.y)*co+8.45;
        const double k=552./(std::max)(1.8,z);
        return {480+u*k,Horizon+3.8*k,k};
    }
    void baySky(){
        bool night=pose.wet;
        for(int y=0;y<Height;y++){
            const double t=double(y)/Horizon;
            Ink c=t<.7?Tint(night?0x091334:0x3158a5,night?0x663786:0xf48289,t/.7):
                Tint(night?0x663786:0xf48289,night?0xe1778a:0xffcd89,(t-.7)/.3);
            if(y>=Horizon)c=Tint(night?0x464478:0x518cab,night?0x081b3d:0x14536c,(y-Horizon)/170.);
            span(0,y,Width,c);
        }
        const int sun=480+int(403*std::sin(.99-view));
        if(night)for(int j=0;j<79;j++)box((j*947+324)%960,(j*j+5*j)%135,2,1,0xffc4af);
        disk(sun,126,night?24:43,night?0xabcaff:0xffe4a0);
        if(night)disk(sun-9,116,22,0x59367e);
        for(int i=0;i<14;i++){
            int x=(197*i+int(view*47)+1920)%1150-140,y=54+i*i%74;
            Ink tone=night?0x824887:0xffaf8f;
            box(x,y,20+i*6,2,tone);box(x+11,y-3,17+i*4,3,tone);
        }
        for(int layer=0;layer<2;layer++){
            int last=180;
            for(int x=-32;x<=992;x+=32){
                double u=x+view*143;
                int peak=Horizon-int((layer?12:23)+(layer?7:10)*std::sin(u*.009+layer*3.)+6*std::sin(u*.038)+4*std::cos(u*.073));
                if(std::abs(x-sun)<100)peak+=18;
                quad({x-32,last},{x,peak},{x,179},{x-32,179},layer?(night?0x242957:0x535884):(night?0x55346b:0xa16a89));
                last=peak;
            }
        }
        for(int j=0;j<182;j++){
            int y=180+(j*j*11+j*7)%167,x=(j*947+pose.ticks/6)%980-20;
            box(x,y,4+j%26,1+j%2,night?0x52528d:0x74b8c2);
            if(j%2==0)box(sun-((j*19)%109),y,7+(j*23)%68,2,night?0x8e8ccc:0xffb78b);
        }
        for(int i=0;i<4;i++){
            int x=(i*247+201+int(view*126)+1920)%1000,y=185+i*7;
            tri({x,y},{x+9,y-18},{x+9,y},Pale);tri({x+11,y},{x+11,y-14},{x+18,y},Red);
            box(x-2,y+2,22,3,Navy);
        }
    }
    void beacon(Slice a){
        auto p=[=](double x,double h){return a.pt(x,h);};
        tri(p(-16,-2),p(-5,4),p(14,-2),0x1e3248);
        tri(p(-8,-1),p(6,3),p(12,-1),0x445269);
        const double spread=37.*std::cos(pose.ticks*.015);
        tri(p(0,19),p(spread,21),p(spread,16),pose.wet?0xf0b06e:0xffdb8e);
        for(int k=0;k<4;k++){
            double w=3.-k*.31,z=k*4.+1;
            quad(p(-w,z),p(w,z),p(w-.31,z+4),p(-w+.31,z+4),k%2?0xe54a46:0xffefcb);
            quad(p(-w,z),p(-w*.33,z),p(-w*.30,z+4),p(-w+.31,z+4),k%2?0x982e49:0x8492ab);
            quad(p(-.35,z+1),p(.35,z+1),p(.35,z+2.3),p(-.35,z+2.3),Navy);
        }
        quad(p(-3,17),p(3,17),p(3,17.8),p(-3,17.8),Dark);
        quad(p(-2,17.8),p(2,17.8),p(2,20.5),p(-2,20.5),Navy);
        quad(p(-1.6,18),p(1.6,18),p(1.6,20.4),p(-1.6,20.4),Gold);
        tri(p(-3,20.4),p(0,23.4),p(3,20.4),0xaf3342);
        disk(int(a.x),p(0,19).y,(std::max)(1,int(a.k*.82)),0xfff9ce);
    }
    void strip(Slice a,Slice b,double x0,double x1,Ink c,double h=0){
        quad(a.pt(x0,h),a.pt(x1,h),b.pt(x1,h),b.pt(x0,h),c);
    }
    void gate(Slice a,bool finish){
        const int w=(std::max)(1,int(a.k*.35));
        for(int side:{-1,1}){
            Pt p=a.pt(side*6.1,5.9);
            box(p.x-w,p.y,w*2,int(a.y)-p.y,Dark);
            box(p.x,p.y,w/2+1,int(a.y)-p.y,finish?Pale:Aqua);
            if(!finish){
                Pt q=a.pt(side*pose.aperture,1.15);
                box(q.x-w/2,q.y,w,int(a.y)-q.y,Aqua);
                box(q.x-w,q.y-2,w*2,w,0xedfff8);
            }
        }
        quad(a.pt(-6.5,5.3),a.pt(6.5,5.3),a.pt(6.5,6.6),a.pt(-6.5,6.6),Dark);
        if(finish)for(int i=-9;i<9;i++){
            double h=i%2?5.3:5.95;
            quad(a.pt(i*.69,h),a.pt((i+1)*.69,h),a.pt((i+1)*.69,h+.65),a.pt(i*.69,h+.65),Pale);
        }else{
            quad(a.pt(-pose.aperture,5.4),a.pt(pose.aperture,5.4),a.pt(pose.aperture,6.5),a.pt(-pose.aperture,6.5),Aqua);
            for(int d:{-1,0,1})tri(a.pt(d*1.4-.5,6.23),a.pt(d*1.4+.5,6.23),a.pt(d*1.4,5.57),Navy);
        }
    }
    void roadway(){
        const int here=int(std::floor(pose.s));
        const Ink fog=pose.wet?0x4b4075:0xba8b9b;
        for(int n=here+157;n>=here-4;--n){
            Slice a=project(n),b=project(n+1.);
            const int s=(n+1440)%1440;
            double haze=Clip((n-pose.s-25.)/190.,0.,.85);
            const bool stripe=(s/3)%2!=0;
            strip(a,b,-10.,10.,Tint(stripe?0x8b645e:0x996c65,fog,haze));
            const Ink tar=pose.wet?(stripe?0x25305a:0x28355f):(stripe?0x414459:0x44475d);
            strip(a,b,-Road,Road,Tint(tar,fog,haze));
            for(int d:{-1,1}){
                strip(a,b,d*5.94,d*6.58,Tint(stripe?0xe14346:0xffedc9,fog,haze));
                strip(a,b,d*5.45,d*5.59,Tint(Pale,fog,haze));
                strip(a,b,d*9.1,d*9.4,Navy,.75);
                quad(a.pt(d*9.1),a.pt(d*9.1,.75),b.pt(d*9.1,.75),b.pt(d*9.1),Tint(stripe?0x3b4962:0x516084,fog,haze));
                strip(a,b,d*9.0,d*9.45,pose.wet?Aqua:Gold,.8);
                if(s%12==0){
                    auto f=a.pt(d*9.2,2.);
                    box(f.x,f.y,int(.15*a.k)+1,int(1.5*a.k),Dark);
                    box(f.x,f.y,int(.15*a.k)+1,int(.5*a.k)+1,Gold);
                }
                if(s%9<4)strip(a,b,d*1.9,d*2.04,Tint(0xffd6aa,fog,haze));
                if(pose.wet&&s%11<6)strip(a,b,d*3.21,d*3.4,0x364573);
            }
            if(s==80||s==777)beacon(project(n,-19));
            if(s%24==0&&s!=0){
                int d=Bend(n+12)>0.?-1:1;
                Slice sign=project(n,8.3*d);
                auto pt=[=](double x,double y){return sign.pt(x*d,y);};
                quad(pt(-.9,.9),pt(.9,.9),pt(.9,2.6),pt(-.9,2.6),Dark);
                quad(pt(.7,2.42),pt(.02,2.42),pt(-.7,1.76),pt(-.05,1.76),Gold);
                quad(pt(-.7,1.76),pt(-.05,1.76),pt(.7,1.06),pt(.02,1.06),Gold);
            }
            if(n>0&&(s==345||s==716||s==1094||s==0)){
                const bool finish=s==0;
                strip(a,b,-6,6,finish?Pale:Navy);
                if(!finish)strip(a,b,-pose.aperture,pose.aperture,Aqua);
                gate(a,finish);
            }
        }
    }
    void coupe(){
        const int dx=int(Clip(pose.yaw*56,-23,23));
        auto p=[&](int x,int y){return Pt{480+x+dx*(432-y)/55,y};};
        auto panel=[&](int a,int b,int c,int d,int y,int z,Ink ink){
            quad(p(a,y),p(b,y),p(d,z),p(c,z),ink);
        };
        panel(-74,74,-93,93,396,435,0x151d2c);
        for(int d:{-1,1}){
            box(480+d*63-12,389,24,42,0x071527);
            box(480+d*63-10,407,20,2,0x2e3448);
            panel(49*d,74*d,51*d,71*d,369,375,0xcb3239);
        }
        panel(-41,41,-49,49,335,340,0xffbd69);
        panel(-49,49,-71,71,340,375,0xe74930);
        panel(-44,44,-58,58,342,368,0x19273f);
        panel(-39,38,-44,51,344,353,pose.wet?0x475285:0x73719a);
        panel(-22,32,-49,-1,344,366,pose.wet?0x323a67:0x424568);
        panel(-6,6,-8,8,335,340,0xffeed8);
        panel(-60,60,-80,80,368,383,0xff7141);
        panel(-80,80,-75,75,383,415,0xce2c32);
        panel(-8,8,-9,9,368,415,0xffe1b4);
        panel(-74,74,-72,72,385,402,0x451a33);
        for(int d:{-1,1}){
            panel(d*71,d*24,d*68,d*24,388,396,pose.braking?0xff4623:0xe53442);
            panel(d*67,d*29,d*67,d*29,389,392,pose.braking?0xfff39a:0xff9275);
            panel(d*44,d*49,d*46,d*51,373,382,Dark);
        }
        panel(-77,77,-78,78,373,377,0x161832);
        panel(-75,75,-77,77,372,374,0xff9751);
        panel(-75,75,-65,65,414,424,0x152137);
        panel(-18,18,-18,18,399,413,0xffce69);
        label(466+dx/2,402,"BL 07",1,Dark);
        for(int d:{-1,1}){
            disk(p(51*d,419).x,419,5,0x768198);disk(p(51*d,419).x,419,3,Dark);
        }
    }
    void paint(){
        baySky();roadway();coupe();
        if(pose.wet)for(int j=0;j<73;j++){
            int x=(j*487+pose.ticks)%960,y=(j*137+pose.ticks*4)%540;
            for(int i=0;i<5;i++)box(x+i/3,y+i*2,1,2,0x91accc);
        }
    }
};
} // namespace bay
