#pragma once
#include "RangeCore.h"
#include <vector>

namespace Loft {
// Each solid can be submitted as an Unreal instance or expanded to GL triangles.
// Cylinder local Z is its axis. Luminous pieces have an independent material ID.
struct Solid {
    V p,size;
    Axes basis;
    uint32_t tint;
    bool cylinder,lit;
};
struct Scene {
    std::vector<Solid> solids;
    V root;
    Axes frame;
    void box(V p,V size,uint32_t tint,Axes axes={},bool glowing=false){
        solids.push_back({root+frame.apply(p),size,frame.local(axes),tint,false,glowing});
    }
    void tube(V p,float dia,float len,uint32_t tint,Axes axes={},bool glowing=false){
        solids.push_back({root+frame.apply(p),{dia,dia,len},frame.local(axes),tint,true,glowing});
    }
    void bar(V a,V b,float w,float h,uint32_t tint,bool glow=false){
        V d=b-a;
        float l=std::sqrt(d.dot(d));
        if(l<.001f)return;
        box((a+b)*.5f,{l,w,h},tint,Axes::rotation(std::atan2(d.y,d.x),std::asin(cap(d.z/l,-1,1))),glow);
    }
    void digit(V p,float h,int n,uint32_t c,bool glow){
        constexpr int bits[]={63,6,91,79,102,109,125,7,127,111};
        for(int j=0;j<7;j++){
            bool horizontal=j==0||j==3||j==6;
            int x=j==1||j==2?1:j==4||j==5?-1:0;
            float z=j==0?2:j==3?-2:j==6?0:(j==1||j==5?1.f:-1.f);
            bool active=(bits[n%10]&(1<<j))!=0;
            if(active||glow)box(p+V{0,x*h*.245f,z*h*.247f},V{.022f,horizontal?.415f:.084f,horizontal?.084f:.415f}*h,active?c:0x203e47,{},active&&glow);
        }
    }
    void crate(V p,float a){
        box(p,{a,a,a},0x9a6039);
        for(int j:{-1,1}){
            box(p+V{0,0,j*a*.45f},{a*1.06f,a*1.06f,9},0xe2ae73);
            for(int k:{-1,1})box(p+V{a*.46f*j,a*.46f*k,0},{11,11,a},0xd1975f);
            bar(p+V{j*.519f*a,-a*.41f,-a*.41f},p+V{j*.519f*a,a*.41f,a*.41f},7,10,0xc89468);
            bar(p+V{-a*.41f,j*.519f*a,a*.41f},p+V{a*.41f,j*.519f*a,-a*.41f},6,10,0xc89468);
        }
        box(p+V{-a*.513f,0,0},{4,a*.29f,a*.18f},0xf0e0b8);
    }
    void hall(){
        solids.clear();solids.reserve(1700);
        constexpr uint32_t beam=0x905335,edge=0xbb7949,iron=0x334048,cream=0xe5c295,
            white=0xffe9c2,teal=0x126069,gold=0xffb141,glass=0xb9e9ef;
        const Axes alongX=Axes::rotation(0,Tau/4);
        // Ground plane, inset lane rails, stance line and paint.
        box({530,0,-19},{2260,2060,38},0xab9b87);
        for(int i=-3;i<10;i++){
            box({i*168.f,0,.12f},{1.1f,2000,.21f},0x75695d);
            for(int j=-5;j<=5;j++)box({i*168.f+84,j*188.f+((i&1)?40:0),.06f},{167,.95f,.11f},0x70665b);
        }
        for(int j=-2;j<=2;j++){
            float y=j*289.f;
            box({1013,y,1.5f},{961,21,3},iron);
            box({1013,y,3.2f},{955,4,1},gold,{},true);
            for(int i=0;i<4;i++)box({640+i*207.f,y,4},{7,32,1.1f},0xcbbfa2);
            box({520,y,.9f},{7,62,1},white);
            for(int s:{-1,1})bar({485,y+22*s,.9f},{502,y*1.f,.9f},4,1,white);
        }
        box({545,0,1.2f},{18,2010,2},iron);
        box({536,0,3},{4,1804,1},gold,{},true);
        for(int j=-12;j<=12;j++)box({518,j*68.f,.67f},{7,32,.75f},gold,Axes::rotation(.42f));
        for(int i:{-1,1}){
            box({22,i*786.f,.65f},{1124,8,.75f},white);
            box({125,i*382.f,.67f},{800,6,1},white);
            box({70,i*365.f,.71f},{561,2,1},gold);
            for(int j=-2;j<=4;j++)box({108.f*j,i*392.f,1.4f},{9,26,1.5f},white);
            for(int j:{-1,1}){
                box({j*201.f,i*157.f,.62f},{66,6,.65f},white);
                box({j*231.f,i*127.f,.62f},{6,60,.65f},white);
            }
        }
        // Rear wall, loading door and five recessed catching bays.
        for(int side:{-1,1}){
            const float x=side>0?1630:-570;
            box({x,0,411},{40,2060,822},cream);
            box({x-23*side,0,86},{9,2040,172},0x687069);
            box({x-25*side,0,175},{12,2040,12},edge);
            for(int j=-3;j<=3;j++){
                float y=j*289.f;
                box({x-38*side,y,371},{44,35,742},beam);
                box({x-38*side,y,43},{51,53,86},iron);
            }
            box({x-42*side,0,518},{39,1998,37},beam);
            box({x-42*side,0,685},{39,1998,35},edge);
        }
        box({-505,0,178},{30,434,356},iron);
        for(int i=0;i<14;i++)box({-486,0,15.f+i*23},{12,401,21},0x587076);
        box({-505,0,371},{40,290,8},glass,{},true);
        for(int j=-2;j<=2;j++){
            float y=j*289.f;
            box({1525,y,207},{45,270,414},0x574338);
            box({1498,y,203},{16,240,380},0x324048);
            for(int a=0;a<12;a++)box({1488,y,33.f+a*30},{7,228,27},a%3==0?0x495457:0x414d50);
            for(int a:{-1,1}){
                box({1477,y+a*122,211},{18,11,400},edge);
                box({1467,y+a*113,214},{3,4,314},0xffbb62,{},true);
            }
            box({1476,y,419},{44,267,13},edge);
            box({1478,y,17},{82,272,34},iron);
            digit({1463,y,354},37,j+3,0xb3beb2,false);
        }
        // Timber roof structure with continuous clerestory glazing.
        for(int side:{-1,1}){
            float s=float(side);
            box({530,1013*s,376},{2200,30,752},cream);
            box({530,989*s,77},{2180,20,154},0x746d5e);
            box({530,978*s,159},{2180,28,15},beam);
            box({530,980*s,600},{2180,36,38},beam);
            box({530,592*s,700},{2220,911,26},0xc88c56,Axes::rotation(0,0,-s*.20f));
            for(int j=0;j<9;j++)box({530,(214+j*91)*s,758.f-j*18},{2214,16,23},beam);
            tube({519,914*s,559},23,2150,0x526064,alongX);
            tube({519,942*s,522},10,2150,0xb56444,alongX);
            for(int j=0;j<6;j++){
                float x=-526+419.f*j;
                box({x,949*s,321},{43,49,642},beam);
                box({x,945*s,56},{60,65,112},iron);
                box({x,929*s,326},{23,18,418},edge);
                bar({x,925*s,421},{x,645*s,643},32,36,beam);
                bar({x,972*s,592},{x,0,792},39,36,beam);
                bar({x,640*s,641},{x,237*s,768},18,19,edge);
                for(int a:{-1,1})box({x+a*15,913*s,555},{6,40,54},iron);
                if(j==5)continue;
                float u=x+211;
                // Multi-pane windows with deep reveals.
                box({u,977*s,369},{267,34,298},beam);
                box({u,955*s,372},{235,18,265},glass,{},true);
                for(int k=-2;k<=2;k++)box({u+k*51,941*s,372},{5,11,268},iron);
                for(int k=-1;k<=1;k++)box({u,937*s,372.f+k*68},{235,10,6},iron);
                box({u,925*s,228},{282,80,18},edge);
                box({u,950*s,521},{287,63,19},edge);
            }
            for(int j=0;j<3;j++){
                float x=720.f+j*363;
                box({x,853*s,313},{360,281,37},beam);
                box({x,720*s,339},{357,11,15},edge);
                for(int k=0;k<4;k++)box({x+k*90-135,718*s,386},{8,8,92},iron);
                box({x,718*s,433},{362,10,10},iron);
                box({x,718*s,385},{362,5,5},iron);
                box({x,801*s,289},{312,15,6},white,{},true);
            }
            for(int j=0;j<11;j++)box({267+j*25.f,862*s,11+j*29.f},{29,139,20},edge);
            bar({245,794*s,98},{540,794*s,412},9,9,iron);
            for(int k=0;k<6;k++)box({265+k*49.f,794*s,56+k*57.f},{7,7,103},iron);
            for(int k=0;k<3;k++)crate({809.f+k*147,795*s,62},124);
            crate({966,793*s,174},99);
            crate({-359,873*s,56},112);
            // Vertical pennants and a split-chevron house emblem.
            box({1312,691*s,478},{9,112,232},teal);
            box({1305,691*s,586},{18,124,12},gold);
            for(int k:{-1,1})bar({1303,691*s+38*k,517},{1303,691*s,472},6,14,white);
            digit({1303,691*s,420},48,2,white,false);
        }
        box({535,0,800},{2240,396,18},glass,{},true);
        for(int j=-1;j<=1;j++)box({535,j*174.f,780},{2240,14,25},iron);
        for(int j=0;j<6;j++){
            float x=-526+419.f*j;
            box({x,0,605},{39,1970,32},beam);
            box({x,0,590},{49,1968,8},edge);
            box({x,0,695},{32,28,199},beam);
            box({x,0,774},{18,402,14},iron);
            for(int k:{-1,1}){
                bar({x,0,774},{x,k*350.f,620},20,22,beam);
                box({x,392.f*k,582},{22,290,8},white,{},true);
            }
        }
        // Suspended four-digit score station.
        for(int i:{-1,1}){
            tube({822,141.f*i,529},6,201,iron);
            box({824,183.f*i,432},{34,19,94},edge);
            box({804,183.f*i,432},{6,6,52},gold,{},true);
        }
        box({820,0,432},{32,356,112},iron);
        box({801,0,432},{9,338,96},0x102631);
        for(int s:{-1,1}){
            box({796,0,432+45.f*s},{4,322,3},0x54dfd9,{},true);
            for(int k=0;k<3;k++)box({795,(113+11*k)*float(s),432},{5,5,23},teal,Axes::rotation(0,0,.35f));
        }
    }
    void targets(const Course& c){
        solids.clear();
        Axes facing=Axes::rotation(0,Tau/4);
        for(int k=0;k<5;k++)digit({795,(k-2.f)*41,432},57,std::min(99999,c.score)/(k==0?10000:k==1?1000:k==2?100:k==3?10:1),0x5af9dd,true);
        for(int i=0;i<5;i++){
            const auto& m=c.marks[i];
            V b=m.p;b.z=10;
            tube(b,99,12,0x243038);tube(b+V{0,0,8},74,6,0x67706b);
            if(!m.visible)continue;
            box({b.x+11,b.y,m.p.z*.5f},{16,12,m.p.z},0x253541);
            box({b.x+2,b.y,m.p.z*.5f},{2,3,m.p.z-58},0x5dd8d2,{},true);
            auto face=[&](float offset,float radius,float thick,uint32_t color,bool light=false){
                tube(m.p+V{offset,0,0},m.radius*radius*2,thick,color,facing,light);
            };
            face(8,1.08f,12,0x202f37);
            face(2,1.f,3,0xff8054,true);
            face(.2f,.92f,2,0x412e2f);
            face(-1,.805f,1.7f,0xe9593e);
            face(-2,.62f,1.2f,0xffebce,true);
            face(-3,.545f,1.1f,0xb9382c);
            face(-4,.35f,1.4f,0xff9951,true);
            face(-5,.225f,1.3f,0xfff0d7,true);
        }
        if(c.impactLife>0)for(int i=0;i<12;i++){
            float t=1-c.impactLife/.32f,phi=Tau*i/12+t*.38f;
            V p=c.impact+V{-t*83,std::sin(phi)*t*106,std::cos(phi)*t*106-41*t*t};
            box(p,V{11,7,14}*(1-t),i%2?0xffd975:0x60ffdf,Axes::rotation(phi,t*7),true);
        }
    }
    void handheld(const Course& c){
        solids.clear();
        int type=c.cfg.gear;
        bool compact=type==2;
        float t=c.visualTime;
        float lift=c.refill>0?std::sin(Tau*.5f*c.refill/c.gun().fill):0;
        float sway=c.speed*std::sin(c.walk);
        float rest=c.stow*26+lift*10;
        float z=-15.9f+c.focus*7+.18f*std::sin(2*t)+.47f*sway-rest;
        root=c.eye()+c.view().apply({41-c.flare*37-c.focus*7,15.9f-15.9f*c.focus+sway*.6f,z});
        frame=c.view().local(Axes::rotation(-.104f*(1-c.focus),.062f+c.kick*2+lift*.32f,-lift*.73f));
        constexpr uint32_t black=0x15222d,matte=0x354653,alloy=0x5d747b,grip=0x253440;
        uint32_t shell=type==1?0xc7693d:0xe4dfcf,accent=c.gun().accent;
        Axes along=Axes::rotation(0,Tau/4);
        // Right glove, cuff and sleeve.
        bar({1,0,-6},{-16,9,-18},8,8,0x245659);
        bar({-2,2,-8},{-6,5,-11},9,9,black);
        bar({-1,1,-7},{-2,2,-8},9.3f,9.4f,accent,true);
        box({1,.4f,-4.7f},{8,6.8f,7.6f},grip,Axes::rotation(-.08f,-.23f));
        for(int i=0;i<3;i++)box({3,-2.f,-3.8f-1.35f*i},{4.2f,2.1f,1.21f},matte,Axes::rotation(0,.2f));
        box({0,0,-3},{5,4,9},black,Axes::rotation(0,.29f));
        float body=compact?15:23,end=compact?11:34;
        box({3,0,.5f},{body,6.2f,6.7f},black);
        box({3,0,3.3f},{body-.4f,5.2f,2.4f},matte);
        box({4,0,4.56f},{body-3,3.6f,.43f},alloy);
        for(int i=0;i<(compact?6:12);i++)box({-2+i*1.05f,0,4.85f},{.57f,3.9f,.46f},black);
        for(int s:{-1,1}){
            float j=float(s);
            box({3,j*3.06f,.83f},{body-1,.7f,3.11f},shell);
            box({1,j*3.49f,1.3f},{7,.22f,1.65f},matte,Axes::rotation(0,.08f));
            box({1,j*3.62f,1.41f},{5,.16f,.41f},accent,Axes::rotation(0,.08f),true);
            for(int i=0;i<3;i++)box({5.5f+i*1.31f,j*3.51f,1.1f},{.68f,.27f,2.05f},black,Axes::rotation(0,-.38f));
            box({compact?-.8f:3.f,j*1.99f,5.52f},{2,1,1.9f},black);
            box({compact?-1.85f:1.91f,j*1.99f,5.89f},{.36f,.55f,.54f},accent,{},true);
        }
        float back=3-body*.5f;
        box({back-.22f,0,1.65f},{.6f,5.5f,3.63f},grip);
        box({back-.58f,0,1.65f},{.3f,4.66f,2.5f},black);
        int lights=std::max(0,int(std::ceil(5.f*c.cells/c.gun().cells)));
        for(int i=0;i<5;i++)box({back-.81f,.74f*(i-2),1.73f},{.17f,.45f,1.43f},i<lights?accent:matte,{},i<lights);
        if(!compact){
            box({21,0,.8f},{17,5.2f,5.3f},grip);
            tube({30,0,1.37f},3.7f,9,black,along);
            box({24,0,3.52f},{11,3.26f,.56f},alloy);
            box({26,0,4.59f},{1.05f,1.2f,2.1f},black);
            box({25.42f,0,5.33f},{.41f,.64f,.53f},accent,{},true);
            for(int i=0;i<9;i++)
                box({14+i*1.71f,0,1.36f},{1,5.67f,3.9f},i==2?accent:matte,Axes::rotation(0,-.17f),i==2);
            if(type==1)box({21,0,.58f},{14,5.98f,2.85f},shell);
            bar({7,0,-2},{type==1?13.f:9.f,0,-14},4.2f,6,matte);
            bar({17,0,-4},{-3,-17,-21},7.5f,8,0x2a5258);
            bar({15,-2,-6},{11,-6,-9},8.3f,8.4f,black);
            box({18,-1,-3},{8,7,5.3f},grip);
            for(int i=0;i<4;i++)box({15+i*1.81f,-3.61f,-1.47f},{1.61f,2.15f,4.01f},matte,Axes::rotation(0,.12f,.18f));
            box({18,-3.85f,1.15f},{7.75f,2.15f,2.14f},grip,Axes::rotation(0,.15f));
        }
        tube({end,0,1.4f},compact?4:4.9f,3,black,along);
        tube({end+.45f,0,1.4f},compact?4.2f:5,.73f,accent,along,true);
        if(c.flare>0){
            float s=c.flare/.07f;
            tube({end+4,0,1.4f},6*s,9*s,accent,along,true);
            for(int i=0;i<4;i++)box({end+2.6f,0,1.4f},V{5,1,13}*s,0xffefbc,Axes::rotation(0,.6f,i*.84f),true);
        }
        root={};frame={};
    }
};
} // namespace Loft
