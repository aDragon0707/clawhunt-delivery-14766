#pragma once
#include <cmath>
#include <algorithm>
#include <array>
#include <cstdint>

namespace bay {
constexpr double Tau=6.283185307179586, Step=1./120., Length=1440.;
constexpr int Hz=120;
constexpr double Gates[4]={345,716,1094,Length};
constexpr double Road=6., Verge=9.5;
inline double Clip(double x,double a,double b){return (std::max)(a,(std::min)(b,x));}
inline double Bend(double s){
    const double a=Tau*s/Length;
    return Tau/Length*(1.+1.28*std::cos(2*a)+1.09*std::cos(4*a+0.8)-.47*std::sin(6*a));
}
inline double Bearing(double s){
    const double a=Tau*s/Length;
    return a+.64*std::sin(2*a)+.2725*std::sin(4*a+.8)+(.47/6)*std::cos(6*a);
}
struct XY { double x=0,y=0; };
struct Circuit {
    static constexpr int N=1440;
    std::array<XY,N+1> line{};
    Circuit(){
        for(int i=0;i<N;i++){
            const double a=Bearing(i+.5);
            line[i+1]={line[i].x+std::sin(a),line[i].y+std::cos(a)};
        }
    }
    XY at(double s,double offset=0) const{
        const double v=s-std::floor(s/Length)*Length;
        const int i=(std::min)(N-1,int(v));
        const double a=Bearing(v);
        return {line[i].x+(v-i)*(line[i+1].x-line[i].x)+offset*std::cos(a),
                line[i].y+(v-i)*(line[i+1].y-line[i].y)-offset*std::sin(a)};
    }
};
struct Course {
    int cutoff[2]={66,70}; // seconds
    double window[2]={2.8,2.35};
    double grip[2]={1.,.73};
    int reserve=3;
};
} // namespace bay
