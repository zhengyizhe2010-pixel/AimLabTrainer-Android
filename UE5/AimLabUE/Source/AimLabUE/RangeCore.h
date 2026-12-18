#pragma once
// Shared by Unreal and the standalone Android input/graphics preview.
// One unit = one Unreal centimetre. X forward, Y right, Z up. Angles in radians.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace Loft {
constexpr float Tau = 6.28318530718f;
inline float cap(float v,float a,float b) { return v<a?a:v>b?b:v; }
inline float smooth(float v,float dest,float rate,float dt) {
    return dest+(v-dest)*std::exp(-rate*dt);
}
struct V {
    float x=0,y=0,z=0;
    V operator+(const V& b) const {return {x+b.x,y+b.y,z+b.z};}
    V operator-(const V& b) const {return {x-b.x,y-b.y,z-b.z};}
    V operator*(float f) const {return {x*f,y*f,z*f};}
    float dot(V b) const {return x*b.x+y*b.y+z*b.z;}
    V cross(V b) const {return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
};
struct Axes {
    V f{1,0,0},r{0,1,0},u{0,0,1};
    V apply(V p) const {return f*p.x+r*p.y+u*p.z;}
    Axes local(const Axes& b) const {return {apply(b.f),apply(b.r),apply(b.u)};}
    static Axes rotation(float yaw=0,float pitch=0,float roll=0) {
        float c=std::cos(yaw),s=std::sin(yaw),a=std::cos(pitch),b=std::sin(pitch);
        V f{c*a,s*a,b},r{-s,c,0},u=f.cross(r);
        float d=std::cos(roll),e=std::sin(roll);
        return {f,r*d+u*e,u*d-r*e};
    }
};
enum Mode { Still, Strafe, Reflex, Mixed, Modes };
enum Control { Stick, Pulse, Focus, Jump, Duck, Charge, Arsenal, Swap, Controls };
enum Screen { Live, Pause, Options, Edit, Loadout, Sessions, Results };
enum Sound { Emit=1, Ping=2, Center=4, Recharge=8, Select=16, Finished=32 };
struct Device { const char* name; int cells; float interval,fill,bounce; bool held; uint32_t accent; };
inline const Device& device(int kind) {
    static const Device list[]={
        {"M4  /  霜蓝",28,.119f,1.25f,.008f,true,0x40e4df},
        {"AK  /  赤曜",22,.164f,1.42f,.015f,true,0xff8655},
        {"P9  /  星芒",12,.21f,.92f,.011f,false,0xffdc74}
    };
    return list[kind];
}
inline int fpsLimit(int i) {constexpr int fps[]={30,45,60,90,120};return fps[i];}
struct Button {float x,y,scale,alpha; int visible;};
struct Layout {
    Button key[Controls]={
        {.135f,.762f,1,.82f,1},{.875f,.679f,1,.90f,1},{.923f,.431f,1,.85f,1},
        {.928f,.884f,1,.79f,1},{.808f,.876f,1,.78f,1},{.754f,.698f,1,.83f,1},
        {.621f,.913f,1,.92f,1},{.075f,.437f,1,.78f,1}
    };
};
struct Profile {
    uint32_t format=0x414c3204u;
    int quality=2,rate=2,sensitivity=10,slot=0,gear=0,sound=1,showFps=0;
    int best[Modes][2]={};
    Layout layouts[3];
    bool valid() const {
        if(format!=0x414c3204u || quality<0 || quality>2 || rate<0 || rate>4 ||
           sensitivity<2 || sensitivity>25 || slot<0 || slot>2 || gear<0 || gear>2 ||
           (sound&~1) || (showFps&~1)) return false;
        for(const auto& m:best) for(int n:m) if(n<0||n>1000000)return false;
        for(const auto& l:layouts) for(const auto& k:l.key)
            if(!(k.x>=0 && k.x<=1 && k.y>=0 && k.y<=1 && k.scale>=.59f &&
                k.scale<=1.61f && k.alpha>=.19f && k.alpha<=1.01f && !(k.visible&~1)))return false;
        return true;
    }
};
static_assert(std::is_trivially_copyable<Profile>::value,"Profile must be POD for storage");
struct Marker {
    V p;
    float radius=55,down=0,age=0;
    bool visible=false;
};
struct Course {
    Profile cfg;
    bool dirty=false;
    int sounds=0;
    Screen screen=Live;
    int mode=Still, seconds=0;
    float clock=0, visualTime=0;
    V pos,velocity;
    float yaw=0,pitch=0, lift=0,liftSpeed=0,walk=0,speed=0;
    bool duck=false,zoom=false,firing=false;
    float crouch=0,focus=0,kick=0,flare=0,hit=0,stow=0;
    float right=0,forward=0;
    Marker marks[5];
    int lit=2;
    int cells=0,shots=0,hits=0,centers=0,streak=0,longest=0,score=0,missed=0;
    bool bull=false,record=false;
    float latency=0,refill=0,wait=0;
    uint32_t seed=3418739u;
    V impact;
    float impactLife=0;
    Course(){ start(Still,0); }
    bool restore(const void* bytes,size_t len) {
        if(len!=sizeof(Profile)||!bytes)return false;
        Profile p;std::memcpy(&p,bytes,sizeof p);
        if(!p.valid())return false;
        cfg=p;cells=gun().cells;return true;
    }
    const Device& gun() const {return device(cfg.gear);}
    int accuracy() const {return shots?(int)std::round(100.0*hits/shots):0;}
    int best() const {return seconds?cfg.best[mode][seconds==60]:0;}
    int remaining() const {return int(std::ceil(std::max(0.f,float(seconds)-clock)));}
    V eye() const { return pos+V{0,0,164+lift-crouch*53+std::sin(walk*2)*speed*1.25f}; }
    Axes view() const {return Axes::rotation(yaw,pitch);}
    float tanHalfVertical() const {return .535f-focus*.193f;}
    void sound(int s){if(cfg.sound)sounds|=s;}
    void cancel(){right=forward=0;firing=false;}
    void switchTo(int index) {
        if(cfg.gear!=index) {
            cfg.gear=index;dirty=true;stow=.34f;cells=gun().cells;
            wait=.2f;refill=kick=0;zoom=false;firing=false;sound(Select);
        }
    }
    void place(int i) {
        Marker& m=marks[i];
        const bool mobile=mode==Strafe || (mode==Mixed && i%2!=0);
        const float phase=clock*(.86f+.08f*i)+i*1.73f;
        m.p={930.f+((i+1)%3)*162.f,(i-2)*289.f+(mobile?std::sin(phase)*98:0),
              164.f+(i%2)*34+(mobile?std::cos(phase*1.31f)*37:0)};
        m.radius=(mode==Reflex?61.f:55.f);
    }
    void start(int type,int duration) {
        mode=type;seconds=duration;clock=0;screen=Live;cancel();
        pos=velocity={};yaw=pitch=lift=liftSpeed=walk=speed=0;
        zoom=duck=record=bull=false;focus=crouch=kick=flare=hit=stow=refill=wait=impactLife=0;
        cells=gun().cells;shots=hits=centers=streak=longest=score=missed=0;latency=0;
        lit=2;
        for(int i=0;i<5;i++){marks[i]=Marker{};place(i);marks[i].visible=(mode!=Reflex||i==lit);}
    }
    void jump(){if(lift<=.001f && liftSpeed<=0){duck=false;liftSpeed=375;}}
    void look(float dx,float dy) {
        const float gain=.000232f*cfg.sensitivity*(1-.42f*focus);
        yaw=std::remainder(yaw+dx*gain,Tau);
        pitch=cap(pitch-dy*gain,-1.22f,1.22f);
    }
    void reload(){if(cells<gun().cells&&refill<=0){refill=gun().fill;sound(Recharge);}}
    void nextLit(){
        marks[lit].visible=false;
        seed=seed*1664525u+1013904223u;
        lit=(lit+1+int((seed>>16)%4))%5;
        marks[lit].age=0;marks[lit].down=.21f;
    }
    // A pulse is an instantaneous in-game selection on the visible disk.
    int pick(float& norm,V& contact) const {
        V ray=view().f,from=eye();
        if(ray.x<=.001f)return -1;
        float closest=1e6f;int idx=-1;
        for(int i=0;i<5;i++) {
            const auto& m=marks[i];if(!m.visible)continue;
            float t=(m.p.x-from.x)/ray.x;
            if(t<=0 || t>=closest)continue;
            V pt=from+ray*t,offset=pt-m.p;
            float d=offset.dot(offset)/(m.radius*m.radius);
            if(d<=1){closest=t;idx=i;norm=std::sqrt(d);contact=pt;}
        }
        return idx;
    }
    void emitPulse(){
        if(screen!=Live || wait>0 || refill>0)return;
        if(!cells){reload();return;}
        cells--;shots++;wait=gun().interval;flare=.07f;sound(Emit);
        float dist=0; V pt; int idx=pick(dist,pt);
        if(idx<0)streak=0;
        else {
            auto& m=marks[idx];latency+=m.age;
            bull=dist<=.35f;centers+=bull?1:0;hits++;streak++;longest=std::max(streak,longest);
            score+=(bull?150:100)+std::min(10,streak-1)*5;
            hit=.18f;impact=pt;impactLife=.32f;sound(bull?Center:Ping);
            m.visible=false;m.down=mode==Mixed?.42f+.09f*idx:.58f;
            if(mode==Reflex)nextLit();
        }
        // Short camera spring. Manual look and spring recovery remain independent.
        float delta=std::min(.068f-kick,gun().bounce*(zoom?.68f:1.f));
        delta=std::min(delta,1.22f-pitch);
        kick+=delta;pitch+=delta;
        if(!cells)reload();
    }
    void finish(){
        screen=Results;cancel();sound(Finished);
        if(seconds && score>best()){
            cfg.best[mode][seconds==60]=score;dirty=true;record=true;
        }
    }
    void advance(float dt){
        if(screen!=Live || !(dt>0))return;
        dt=std::min(dt,.25f);
        while(dt>.000001f && screen==Live){
            float d=std::min(.008333333f,dt);dt-=d;step(d);
        }
    }
    void step(float d) {
        visualTime+=d;clock+=d;
        if(seconds && clock+.0001f>=seconds){clock=float(seconds);finish();return;}
        float len=std::sqrt(right*right+forward*forward);
        float k=(len<.07f?0:(duck?174:zoom?212:403)/std::max(1.f,len));
        V desired=Axes::rotation(yaw).apply({forward*k,right*k,0});
        velocity=velocity+(desired-velocity)*(1-std::exp(-(k>0?12:18)*d));
        pos=pos+velocity*d;pos.x=cap(pos.x,-437,474);pos.y=cap(pos.y,-753,753);
        speed=std::sqrt(velocity.dot(velocity))/403;walk+=speed*d*8;
        liftSpeed-=960*d;lift+=liftSpeed*d;
        if(lift<0)lift=liftSpeed=0;
        crouch=smooth(crouch,duck?1.f:0.f,12,d);
        focus=smooth(focus,zoom?1.f:0.f,14,d);
        float next=smooth(kick,0,6,d);pitch=cap(pitch+next-kick,-1.22f,1.22f);kick=next;
        for(float* t:{&flare,&wait,&hit,&impactLife,&stow})*t=std::max(0.f,*t-d);
        if(refill>0){refill=std::max(0.f,refill-d);if(!refill){cells=gun().cells;sound(Select);}}
        for(int i=0;i<5;i++) {
            auto& m=marks[i];place(i);
            if(mode==Reflex && i!=lit)continue;
            if(!m.visible){
                m.down-=d;
                if(m.down<=0){m.visible=true;m.age=0;}
            }else{
                m.age+=d;
                if(mode==Reflex && m.age>=1.65f){missed++;streak=0;nextLit();break;}
            }
        }
        if(firing && gun().held)emitPulse();
    }
};
} // namespace Loft
