#pragma once
#include "Layout.h"
#include <cstdio>

namespace bay {
using Ink=std::uint32_t;
constexpr int Width=960, Height=540, Horizon=174;
constexpr Ink Dark=0x0b1b32, Navy=0x162e47, Pale=0xe5f4f3, Aqua=0x51f5d2, Gold=0xffcc61, Red=0xff6555;
struct Pt {int x,y;};
inline int LerpI(int a,int b,double t){return int(a+(b-a)*t);}
inline Ink Tint(Ink a,Ink b,double t){
    t=Clip(t,0,1);
    auto c=[=](int shift){return Ink(LerpI((a>>shift)&255,(b>>shift)&255,t))<<shift;};
    return c(16)|c(8)|c(0);
}
// Original 5x7 glyphs. Each byte is one row, high bit at the left.
inline const unsigned char* Glyph(char ch){
    static constexpr unsigned char rows[][7]={
    {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
    {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
    {15,16,16,19,17,17,15},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},
    {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},{17,25,25,21,19,19,17},{14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{30,1,1,14,16,16,31},
    {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14},{0,0,0,0,0,6,6},{1,1,2,4,8,16,16},
    {0,0,0,31,0,0,0},{0,4,4,31,4,4,0},{0,4,4,0,4,4,0},
    {0,8,4,2,4,8,0},{17,2,4,8,16,17,0},{0,0,0,0,0,0,0}};
    if(ch>='A'&&ch<='Z')return rows[ch-'A'];
    if(ch>='0'&&ch<='9')return rows[26+ch-'0'];
    const char* extra="./-+:>%";
    for(int i=0;i<7;i++)if(ch==extra[i])return rows[36+i];
    return rows[43];
}
struct Raster {
    Ink* data;
    void span(int x,int y,int end,Ink col){
        if(unsigned(y)>=Height||x>=Width||end<=0||end<=x)return;
        std::fill(data+y*Width+(std::max)(0,x),data+y*Width+(std::min)(Width,end),col|0xff000000u);
    }
    void box(int x,int y,int w,int h,Ink col){
        for(int i=(std::max)(0,y);i<(std::min)(Height,y+h);++i)span(x,i,x+w,col);
    }
    void disk(int x,int y,int radius,Ink col){
        for(int i=-radius;i<=radius;i++){
            const int l=int(std::sqrt(double(radius*radius-i*i)));
            span(x-l,y+i,x+l+1,col);
        }
    }
    void tri(Pt a,Pt b,Pt c,Ink col){
        if(a.y>b.y)std::swap(a,b);
        if(b.y>c.y)std::swap(b,c);
        if(a.y>b.y)std::swap(a,b);
        for(int y=(std::max)(0,a.y);y<(std::min)(Height,c.y);y++){
            Pt p=y<b.y?a:b,q=y<b.y?b:c;
            int x=LerpI(a.x,c.x,double(y-a.y)/(c.y-a.y));
            int z=LerpI(p.x,q.x,double(y-p.y)/(q.y-p.y));
            if(x>z)std::swap(x,z);
            span(x,y,z+1,col);
        }
    }
    void quad(Pt a,Pt b,Pt c,Pt d,Ink col){tri(a,b,c,col);tri(c,d,a,col);}
    void label(int x,int y,const char* s,int size,Ink color){
        for(;*s;s++,x+=6*size){
            const auto* rows=Glyph(*s);
            for(int row=0;row<7;row++)for(int j=0;j<5;j++)
                if(rows[row]&(16>>j))box(x+j*size,y+row*size,size,size,color);
        }
    }
    template<typename... Values> void text(int x,int y,int size,Ink color,const char* format,Values... values){
        char s[100]{}; std::snprintf(s,sizeof(s),format,values...);label(x,y,s,size,color);
    }
    void tag(int x,int y,int w,int h,Ink col){
        quad({x+8,y},{x+w,y},{x+w-8,y+h},{x,y+h},col);
    }
};
} // namespace bay
