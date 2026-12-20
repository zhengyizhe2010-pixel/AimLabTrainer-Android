#pragma once
// Shared by Unreal and the standalone Android input/graphics preview.
// One unit = one Unreal centimetre. X forward, Y right, Z up. Angles in radians.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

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
enum Control { Stick, Pulse, Focus, Jump, Duck, Charge, Arsenal, Swap, LeftFire, ChangeView, Showcase, Spectator, Controls };
enum Screen { Live, Pause, Options, Edit, Loadout, Sessions, Results, Inspect, Flight };
enum Sound { Emit=1, Ping=2, Center=4, Recharge=8, Select=16, Finished=32, Tink=64, Seat=128 };
#include "RangeVillage.h"
struct Device { const char* name; int cells; float interval,fill,bounce; bool held; uint32_t accent; };
inline const Device& device(int kind) {
    static const Device list[]={
        {"M4  /  夜巡",28,.119f,1.25f,.008f,true,0x91ceca},
        {"AK  /  胡桃",22,.164f,1.42f,.015f,true,0xda9163},
        {"P9  /  玄铁",12,.21f,.92f,.011f,false,0xe8c572},
        {"S5  /  流星",35,.081f,1.05f,.005f,true,0x69e1d5},
        {"R8  /  远山",10,.41f,1.67f,.020f,false,0xf89660},
        {"B3  /  暮鸦",24,.088f,1.32f,.006f,false,0xdca071},
        {"L6  /  霜原",45,.137f,1.89f,.012f,true,0x94c5e8},
        {"M200  /  狙击步枪",5,1.14f,2.18f,.032f,false,0x80f0df}
    };
    return list[kind];
}
inline int fpsLimit(int i) {constexpr int fps[]={30,45,60,90,120,144};return fps[i];}
struct Button {float x,y,scale,alpha; int visible;};
struct Layout {
    Button key[Controls]={
        {.135f,.762f,1,.82f,1},{.875f,.679f,1,.90f,1},{.923f,.431f,1,.85f,1},
        {.928f,.884f,1,.79f,1},{.808f,.876f,1,.78f,1},{.754f,.698f,1,.83f,1},
        {.636f,.913f,1,.92f,1},{.074f,.246f,.9f,.72f,1},{.095f,.454f,1,.79f,1},
        {.839f,.25f,.85f,.9f,1},{.922f,.25f,.85f,.86f,1},
        {.165f,.246f,.9f,.85f,1}
    };
};
struct Outfit {
    const char* name;
    int number;
    uint32_t swatch,accent,visor;
};
constexpr int OutfitCount=6;
inline const Outfit& outfit(int id){
    static constexpr Outfit wardrobe[OutfitCount]={
        {"夜巡", 7,0x445970,0xffb154,0xdf9421},
        {"沙隼",12,0xcdac7c,0x68f4e2,0x13a1bc},
        {"霜雪",19,0xdee9ed,0x66c9ff,0x3683ec},
        {"赤焰",26,0xd54842,0xff8858,0xf85021},
        {"青藤",31,0x53825c,0xc3e983,0x78bb34},
        {"紫电",46,0x7758bf,0xef8efd,0xd937ec}
    };
    return wardrobe[id];
}
struct Profile {
    uint32_t format=0x414c3430u;
    int quality=2,rate=2,sensitivity=100,ads=65,slot=0,gear=0,sound=1,showFps=0,vfx=1,third=1,skinId=0,joystick=135,site=0;
    int best[Modes][2]={},insideBest[Modes][2]={};
    int& high(int scene,int m,int t){return (scene==3?isleBest:scene==2?townBest:scene?insideBest:best)[m][t];}
    Layout layouts[3];
    int townBest[Modes][2]={},isleBest[Modes][2]={};
    bool valid() const {
        if(format!=0x414c3430u || joystick<50 || joystick>210 || skinId<0 || skinId>=OutfitCount || site<0 || site>3 || quality<0 || quality>2 || rate<0 || rate>5 ||
           sensitivity<20 || sensitivity>200 || ads<15 || ads>150 || slot<0 || slot>2 || gear<0 || gear>=equipmentCount ||
           (sound&~1) || (showFps&~1) || (vfx&~1) || (third&~1)) return false;
        for(const auto& m:isleBest) for(int n:m) if(n<0||n>1000000)return false;
        for(const auto& m:townBest) for(int n:m) if(n<0||n>1000000)return false;
        for(const auto& m:insideBest) for(int n:m) if(n<0||n>1000000)return false;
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
enum Finish : uint32_t {
    Brick=2u<<24, Plaster=3u<<24, Tile=4u<<24, Paving=5u<<24, Glass=6u<<24,
    Timber=7u<<24, Leaves=8u<<24, Lawn=9u<<24, Stone=10u<<24, Slats=11u<<24,
    Steel=12u<<24, Bark=13u<<24, Sky=14u<<24, Rubber=15u<<24, Fabric=16u<<24,
    Leather=17u<<24, Ash=18u<<24, Trunk=19u<<24, Brass=20u<<24, Visor=21u<<24
};
struct Solid {
    V p,size;
    Axes basis;
    uint32_t tint;
    bool cylinder,lit;
    bool oval=false;
};
struct Impression {
    V at,normal;
    int target=-1;
    uint32_t material=0;
    float width=0;
    V tangent;
    uint32_t pattern=0;
};
// Every effect keeps its own origin. Turning after a shot must not drag
// the previous cloud, ejected casing or fragments around with the camera.
struct Pose {
    V root,muzzle,side;
    Axes frame;
};
struct ShotFX {
    Pose pose;
    V impact,normal;
    float birth=-10,aim=0;
    int gear=0,material=-1,serial=0;
    bool plate=false;
    float rnd(int lane) const{
        uint32_t h=uint32_t(serial)*0x73b92717u+(uint32_t(lane)+177u)*0x85ebca6bu;
        h^=h>>15;h*=0x2c1b3c6du;h^=h>>12;h*=0x297a2d39u;h^=h>>15;
        return float(h>>8)/16777216.f;
    }
};
struct Course {
    std::vector<Solid> walls;
    static constexpr int maxMarks=80;
    Impression scars[maxMarks];
    int count=0,cursor=0;
    uint32_t scatterSeed=0xb367a691u;
    static constexpr int maxFX=8;
    ShotFX events[maxFX];
    int displayed=0;
    float muzzleLength()const{return cfg.gear==7?78.f:cfg.gear==2?15.9f:cfg.gear==1?50.f:cfg.gear==3?39.f:cfg.gear==4?59.f:cfg.gear==5?43.5f:cfg.gear==6?56.5f:47.f;}
    #include "RangeReload.inl"
    Pose pose()const{
        if(thirdPerson())return externalPose();
        const bool pistol=cfg.gear==2,ak=cfg.gear==1;
        float dip=reloadLift();
        float sway=std::sin(walk)*speed;
        float rest=stow*30-dip*(pistol?12.5f:13.8f)+sprintMix*4.1f+slideMix*1.8f;
        float recoil=std::min(flare*13,1.f);
        float x=(pistol?43:42)-recoil*2.1f+dip*(cfg.gear==5?15.f:7.f);
        float y=(pistol?14.4f:16.7f)*(1-focus)+sway*.49f+dip*(pistol?-2.5f:1.8f);
        float aimHeight=pistol?5.5f:(ak?6.9f:8.1f);
        float z=(-15.3f+.19f*std::sin(2.2f*visualTime)+.58f*sway)*(1-focus)-focus*aimHeight-rest;
        Pose v;
        v.root=eye()+view().apply({x,y,z});
        v.frame=view().local(Axes::rotation((pistol?-.095f:-.15f)*(1-focus)-dip*.44f-.25f*sprintMix+.082f*slideMix,
              .068f*(1-focus)+kick*.99f+dip*.132f,-.031f*(1-focus)-dip*1.04f+recoil*.014f-.26f*sprintMix+.19f*slideMix));
        v.muzzle=v.root+v.frame.apply({muzzleLength(),0,pistol?1.72f:1.1f});
        v.side=v.root+v.frame.apply({pistol?5.6f:8.2f,pistol?2.3f:2.9f,pistol?2.2f:1.7f});
        return v;
    }
    const ShotFX& lastFX()const{return events[shots%maxFX];}
    float heat()const{
        if(screen==Inspect || screen==Flight || !shots || cfg.gear!=lastFX().gear)return 0;
        float t=visualTime-lastFX().birth;
        float k=cap((.073f-t)/.060f,0,1);
        return k*k*(cfg.vfx?1.f:.18f);
    }
    // Guarantee a visible first frame even if the screen misses a refresh.
    void presentFX(){
        if(displayed!=shots && shots>0){
            auto& newest=events[shots%maxFX];
            newest.birth=std::max(newest.birth,visualTime-.012f);
        }
        displayed=shots;
    }
    struct Bounds { V lo,hi;size_t first,end,skip; };
    std::vector<Bounds> index;
    void splitWalls(size_t first,size_t end){
        V lo{1e8f,1e8f,1e8f},hi=lo*(-1);
        for(size_t i=first;i<end;i++){
            auto& w=walls[i];
            auto extent=[&](float x,float y,float z){
                return .5f*(std::abs(x)*w.size.x+std::abs(y)*w.size.y+std::abs(z)*w.size.z)+.2f;
            };
            auto& a=w.basis;V e{extent(a.f.x,a.r.x,a.u.x),extent(a.f.y,a.r.y,a.u.y),extent(a.f.z,a.r.z,a.u.z)};
            V b=w.p-e,c=w.p+e;
            lo={std::min(b.x,lo.x),std::min(b.y,lo.y),std::min(b.z,lo.z)};
            hi={std::max(c.x,hi.x),std::max(c.y,hi.y),std::max(c.z,hi.z)};
        }
        size_t at=index.size();
        index.push_back({lo,hi,first,end,0});
        if(end-first>10){
            V span=hi-lo;bool x=span.x>=span.y;
            auto project=[&](const Solid& a){return span.z>std::max(span.x,span.y)?a.p.z:x?a.p.x:a.p.y;};
            size_t mid=(first+end)/2;
            std::nth_element(walls.begin()+first,walls.begin()+mid,walls.begin()+end,
                [&](const Solid& a,const Solid& b){return project(a)<project(b);});
            index[at].end=first;splitWalls(first,mid);splitWalls(mid,end);
        }
        index[at].skip=index.size();
    }
    void setWorld(const std::vector<Solid>& solids) {
        walls.clear();
        for (const auto& s:solids) {
            uint32_t kind=s.tint&0xff000000u;
            if((!s.cylinder||kind==Trunk||kind==Bark)&&!s.oval&&!s.lit && kind!=Sky && kind!=Leaves &&
               s.size.x*s.size.y*s.size.z>270) walls.push_back(s);
        }
        index.clear();if(!walls.empty())splitWalls(0,walls.size());
    }
    float sample(){
        scatterSeed^=scatterSeed<<13;
        scatterSeed^=scatterSeed>>17;
        scatterSeed^=scatterSeed<<5;
        return float(scatterSeed>>8)*(1.f/16777216.f);
    }
    float spread() const {
        float movement=cap((speed-.025f)/.975f,0,1);
        return (movement*(cfg.gear==1?.030f:cfg.gear==0?.023f:cfg.gear==7?.019f:.022f)
              +cap(lift*.09f,0,1)*.031f)*(1.f-(cfg.gear==7?.95f:.64f)*focus);
    }
    V pulseRay() {
        float radius=spread();
        if(radius<.00001f)return view().f;
        float theta=Tau*sample();
        radius*=std::sqrt(sample());
        return view().apply({1.f,radius*std::cos(theta),radius*std::sin(theta)});
    }
    // Intersect in local coordinates so marks lie on the nearest visible surface.
    bool wallContact(V origin,V direction,float& distance,V& normal,uint32_t& finish) const{
        bool found=shoreContact(origin,direction,distance,normal,finish);
        if(walls.empty())return found;
        auto inv=[](float v){return std::abs(v)<1e-9f?1.e9f:1/v;};
        V div{inv(direction.x),inv(direction.y),inv(direction.z)};
        for(size_t node=0;node<index.size();){
            auto& cell=index[node]; V a=cell.lo-origin,b=cell.hi-origin;
            float nearT=0,farT=distance;
            auto slab=[&](float x,float y,float t){float l=x*t,h=y*t;nearT=std::max(nearT,std::min(l,h));farT=std::min(farT,std::max(l,h));};
            slab(a.x,b.x,div.x);slab(a.y,b.y,div.y);slab(a.z,b.z,div.z);
            if(nearT>farT){node=cell.skip;continue;}
            ++node;
            for(size_t j=cell.first;j<cell.end;j++){
            const Solid& wall=walls[j];
            V delta=origin-wall.p;
            float rad=.5f*(wall.size.x+wall.size.y+wall.size.z);
            if(std::abs(delta.x)>std::abs(direction.x)*distance+rad||
               std::abs(delta.y)>std::abs(direction.y)*distance+rad||
               std::abs(delta.z)>std::abs(direction.z)*distance+rad)continue;
            float nearD=0.f,farD=distance; V norm;
            auto clip=[&](V axis,float size){
                float o=delta.dot(axis),d=direction.dot(axis),r=.5f*size;
                if(std::abs(d)<.000001f)return std::abs(o)<=r;
                float a=(-r-o)/d,b=(r-o)/d;
                if(a>b)std::swap(a,b);
                if(a>nearD){nearD=a;norm=axis*(d<0?1.f:-1.f);}
                farD=std::min(farD,b);
                return nearD<=farD;
            };
            if(clip(wall.basis.f,wall.size.x) && clip(wall.basis.r,wall.size.y) &&
               clip(wall.basis.u,wall.size.z) && nearD>2.f && nearD<distance){
                distance=nearD;normal=norm;finish=wall.tint>>24;found=true;
            }
            }
        }
        return found;
    }
    void stamp(V point,V normal,int target,uint32_t finish,V ray={}){
        V place=point;
        if(target>=0){place=point-marks[target].p;place.x=-6.8f;}
        float size=(target>=0?10.9f:(cfg.gear==7?18.4f:13.7f))*(.9f+.2f*sample());
        scars[cursor]={place,normal,target,finish,size,ray-normal*ray.dot(normal),
                       uint32_t(shots)*2654435761u+uint32_t(size*12000)};
        cursor=(cursor+1)%maxMarks;count=std::min(count+1,maxMarks);

    }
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
    #include "RangeTraversal.inl"
    #include "RangeMotion.inl"
    #include "RangeField.inl"
    Course(){ start(Still,0); }
    bool restore(const void* bytes,size_t len) {
        if((len!=sizeof(Profile)&&len!=offsetof(Profile,townBest)&&len!=offsetof(Profile,isleBest))||!bytes)return false;
        Profile p;std::memcpy(&p,bytes,len);
        if(!p.valid())return false;
        cfg=p;dirty=len!=sizeof(Profile);cells=gun().cells;
        if(cfg.site>=2)start(Still,0);
        return true;
    }
    const Device& gun() const {return device(cfg.gear);}
    int accuracy() const {return shots?(int)std::round(100.0*hits/shots):0;}
    int best() const {return seconds?(island()?cfg.isleBest:cfg.site>=2?cfg.townBest:cfg.site?cfg.insideBest:cfg.best)[mode][seconds==60]:0;}
    int remaining() const {return int(std::ceil(std::max(0.f,float(seconds)-clock)));}
    // Free camera owns separate coordinates. The player and round stay put.
    V flightEye,flightVelocity;
    float flightYaw=0,flightPitch=0,vertical=0;
    int flightSpeed=1;
    bool cleanView=false;
    void launchFlight(bool aerial=false){
        cancel();flightVelocity={};vertical=0;cleanView=false;
        resetMotion();speed=lift=liftSpeed=0;velocity={};crouch=duck?1.f:0.f;
        flightYaw=aerial?(cfg.site?.26f:.33f):yaw;
        flightPitch=aerial?(cfg.site?-.24f:-.65f):-.21f;
        flightEye=aerial?(cfg.site?V{-567,-485,416}:V{-986,-613,1510}):head()-Axes::rotation(yaw).f*374+V{0,0,153};
        if(aerial&&cfg.site>=2){flightEye={-1890,-1420,3370};flightYaw=.44f;flightPitch=-.82f;}
        if(aerial&&island()){flightEye={-8850,9650,16400};flightYaw=-.85f;flightPitch=-1.05f;}
        if(!aerial&&cfg.site==1){flightEye.x=std::max(flightEye.x,-606.f);flightEye.y=cap(flightEye.y,-898,898); }
        clearShots();for(auto& r:crowd)r.flash=r.kick=0;
        screen=Flight;
    }
    void flyStep(float dt){
        const auto frame=Axes::rotation(flightYaw,flightPitch);
        V direction=frame.apply({forward,right,0})+V{0,0,vertical};
        float scale=flightSpeed==0?312.f:(flightSpeed==1?936.f:2496.f);
        V desired=direction*(scale/std::max(1.f,std::sqrt(direction.dot(direction))));
        while(dt>.000001f){
            float time=std::min(.0083333f,dt);dt-=time;
            flightVelocity=flightVelocity+(desired-flightVelocity)*(1-std::exp(-11.f*time));
            flightEye=flightEye+flightVelocity*time;
            if(cfg.site>=2)moveCrowd(time);
        }
    }
    void flyLook(float dx,float dy){
        float turn=cfg.sensitivity*.000029f;
        flightYaw=std::remainder(flightYaw+dx*turn,Tau);
        flightPitch=cap(flightPitch-dy*turn,-1.54f,1.54f);
    }
    float burstPause=0,sideShift=0;
    int burst=0,salvo=0;
    float orbit=2.43f,inspectHeight=0,inspectionZoom=0;
    bool thirdPerson() const {return screen==Inspect || screen==Flight || (cfg.third && focus<.53f&&!inside());}
    V head() const {if(afloat())return pos+V{0,0,146+2*std::cos(stroke*2)};return pos+V{0,0,164+lift-crouch*53-slideMix*83-5*sprintMix-std::cos(walk*2)*speed*.86f};}
    V dais()const{return island()?V{0,12600,earth(0,12600)}:V{};}
    V centre()const {return screen==Inspect?dais()+V{0,0,88+inspectionZoom*48}:head();}
    float bodyYaw()const{return screen==Inspect?.0f:yaw;}
    float bodyPitch()const{return screen==Inspect?-.24f:pitch;}
    V base()const{return screen==Inspect?dais():pos+V{0,0,lift};}
    V eye()const{
        if(screen==Flight)return flightEye;
        if(screen==Inspect)return centre()-Axes::rotation(orbit,-.068f+inspectHeight).f*(262-inspectionZoom*115);
        if(!thirdPerson())return head();
        Axes basis=Axes::rotation(yaw,pitch);
        float change=cap(focus/.53f,0,1);
        V d=basis.apply({-302+213*change-18*sprintMix,0,47-11*change+15*slideMix});
        V p=head()+d;
        if(afloat()){
            float b=backAmount();
            p=head()+basis.apply({-244+17*b,-23*b,85+61*b});
            p.z=std::max(p.z,92.f+49*b);
        }
        p.z=std::max(p.z,island()?std::max(16.f,earth(p)+21):16.f);
        if(cfg.site<2)p.x=std::max(p.x,-638.f);
        else {
            V axis=p-head();float limit=1;V n;uint32_t mat;
            float distance=std::sqrt(axis.dot(axis));
            if(distance>1){
                float stop=distance;
                if(wallContact(head(),axis*(1/distance),stop,n,mat))limit=cap((stop-13)/distance,.08f,1.f);
            }
            p=head()+axis*limit;
        }
        return p;
    }
    Axes view()const{
        if(screen==Flight)return Axes::rotation(flightYaw,flightPitch);
        if(screen==Inspect)return Axes::rotation(orbit,-.068f+inspectHeight);
        Axes a=Axes::rotation(yaw,pitch);
        if(!thirdPerson())return a;
        V d=head()+a.f*930-eye();
        if(afloat()){
            float b=backAmount();
            d=head()+a.f*(158-161*b)-eye()-V{0,0,21+19*b};
        }
        return Axes::rotation(std::atan2(d.y,d.x),std::atan2(d.z,std::sqrt(d.x*d.x+d.y*d.y)));
    }
    float tanHalfVertical() const {return screen==Flight?.57f:screen==Inspect?.465f:.535f+(thirdPerson()?.062f*(1-cap(focus/.53f,0,1)):0)-focus*(cfg.gear==7?.402f:cfg.gear==4?.276f:.193f);}
    void flipView(){cfg.third^=1;zoom=false;focus=0;dirty=true;sound(Select);}
    V chest()const{
        if(screen==Inspect)return dais()+V{0,0,140.f+std::sin(visualTime*2.3f)*.28f};
        float w=walk,air=cap(lift/50,0,1);
        V swing{speed*(3.83f+.68f*std::sin(2*w))+air*4,
                speed*1.07f*std::sin(w)+.0031f*velocity.dot(Axes::rotation(yaw).r),
                140+lift-47*crouch+(-std::cos(w*2)*1.86f-1.78f)*speed-4*air+.32f*std::sin(visualTime*2.3f)};
        swing=swing+V{4.13f*sprintMix-23*slideMix,-9*slideMix,-75*slideMix-3*sprintMix};
        return pos+Axes::rotation(yaw).apply(swing);
    }
    Pose externalPose()const{
        const bool pistol=cfg.gear==2,show=screen==Inspect;
        float dip=reloadLift();
        float slope=cap(bodyPitch(),-.94f,.84f);
        float recoil=show?0:std::min(flare*13,1.f);
        Axes basis=Axes::rotation(bodyYaw(),0).local(upperBody());
        slope-=show?0:speed*.116f*(firing?.24f:1.f)+sprintMix*.158f+slideMix*.15f;
        V anchor=chest()+basis.apply({4,pistol?7.8f:14.4f,7.37f});
        Pose v;
        v.frame=basis.local(Axes::rotation(pistol?-.062f:-.105f,slope+.031f+recoil*.026f+dip*.275f,-dip*.85f-(show?0:sprintMix*.24f)));
        v.root=anchor+v.frame.apply({(pistol?46.f:26.f)-recoil*2.7f-dip*5.8f,-dip*5.3f,-dip*3.7f});
        v.muzzle=v.root+v.frame.apply({muzzleLength(),0,pistol?1.72f:1.1f});
        v.side=v.root+v.frame.apply({pistol?5.6f:8.2f,pistol?2.3f:2.9f,pistol?2.2f:1.7f});
        return v;
    }
    void sound(int s){if(cfg.sound)sounds|=s;}
    void cancel(){right=forward=vertical=0;flightVelocity={};firing=sprintStick=sprinting=false;duckAt=-4;salvo=0;}
    void switchTo(int index) {
        if(cfg.gear!=index) {
            cfg.gear=index;dirty=true;stow=.34f;cells=gun().cells;
            wait=.2f;salvo=burst=0;burstPause=sideShift=refill=kick=0;zoom=false;firing=false;sound(Select);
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
        burst=0;burstPause=sideShift=0;
        knockouts=receipts=0;lastVictim=-1;for(auto& entry:notices)entry=Notice{};
        displayed=0;for(auto& fx:events)fx=ShotFX{};
        casingCursor=0;for(auto& shell:shells)shell=Shell{};
        count=cursor=0;mode=type;seconds=duration;clock=0;screen=Live;cancel();
        pos=velocity={};yaw=pitch=lift=liftSpeed=walk=speed=0;resetMotion();landing();
        zoom=duck=record=bull=false;focus=crouch=kick=flare=hit=stow=refill=wait=0;
        cells=gun().cells;shots=hits=centers=streak=longest=score=missed=0;latency=0;
        lit=2;
        for(int i=0;i<5;i++){marks[i]=Marker{};place(i);marks[i].visible=cfg.site<2&&(mode!=Reflex||i==lit);}
        if(cfg.site>=2)for(int i=0;i<botCount;i++)spawn(i,true);
    }
    void jump(){if(!swimming&&lift<=.001f && liftSpeed<=0){duckAt=-4;slideLeft=0;duck=false;liftSpeed=sprinting?414.f:390.f;}}
    void look(float dx,float dy) {
        const float gain=.0000357f*(cfg.gear==7?1-.66f*focus:1)*(cfg.sensitivity+(cfg.ads-cfg.sensitivity)*focus);
        if(cfg.gear==1){
            if(dy>0)kick=std::max(0.f,kick-dy*gain*.90f);
            if(dx*sideShift<0)sideShift=std::copysign(std::max(0.f,std::abs(sideShift)-std::abs(dx*gain)),sideShift);
        }
        yaw=std::remainder(yaw+dx*gain,Tau);
        pitch=cap(pitch-dy*gain*.90f,-1.22f,1.22f);
    }
    void reload(){if(cells<gun().cells&&refill<=0){salvo=0;zoom=false;refill=gun().fill;sound(Recharge);}}
    void nextLit(){
        marks[lit].visible=false;
        seed=seed*1664525u+1013904223u;
        lit=(lit+1+int((seed>>16)%4))%5;
        marks[lit].age=0;marks[lit].down=.21f;
    }
    // A pulse is an instantaneous in-game selection on the visible disk.
    int pick(V ray,float& norm,V& contact) const {
        V from=eye();
        if(cfg.site>=2||ray.x<=.001f)return -1;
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
        if(screen!=Live || swimming || wait>0 || refill>0)return;
        if(!cells){reload();return;}
        cells--;shots++;wait=gun().interval;flare=.07f;sound(Emit);
        if(cfg.gear==5){
            salvo=salvo?salvo-1:2;
            if(!cells)salvo=0;
            if(!salvo)wait=.30f;
        }
        int oldCursor=cursor;
        float dist=0; V pt; V ray=pulseRay(); int idx=pick(ray,dist,pt);
        V from=eye();
        float depth=idx<0?(island()?38200.f:10500.f):(pt.x-from.x)/ray.x;
        V norm;uint32_t finish=0;
        bool wall=wallContact(from,ray,depth,norm,finish);
        int part=0,runner=cfg.site>=2?selectRunner(from,ray,depth,part):-1;
        if(runner>=0){pt=from+ray*depth;tag(runner,part,pt);}
        else if(wall){if(finish!=27)stamp(from+ray*depth,norm,-1,finish,ray);streak=0;}
        else if(idx<0)streak=0;
        else {
            auto& m=marks[idx];latency+=m.age;
            bull=dist<=.35f;centers+=bull?1:0;hits++;streak++;longest=std::max(streak,longest);
            score+=(bull?150:100)+std::min(10,streak-1)*5;
            int region=bull?InnerRing:dist<.68f?MiddleRing:OuterRing;
            int value=pointsFor(cfg.gear,region);
            feedback(pt,-1-idx,region,value,-1);
            hit=.22f;stamp(pt,{-1,0,0},idx,0,ray);sound(bull?Center:Ping);
            m.visible=false;m.down=mode==Mixed?.42f+.09f*idx:.58f;
            if(mode==Reflex)nextLit();
        }
        // Fictional arcade recoil. Swiping against the rise subtracts from
        // outstanding spring travel, so the view won't dip on trigger release.
        float delta=std::min(.068f-kick,gun().bounce*(zoom?.50f:.82f));
        if(cfg.gear==1){
            burst=burstPause>0?std::min(20,burst+1):1;
            burstPause=.247f;
            delta=std::min(.206f-kick,(.015f+.0027f*std::min(burst,5))*(zoom?.53f:1.f));
            float drift=burst<3?0.f:.0032f*std::sin(float(burst-2)*.86f);
            sideShift+=drift;yaw=std::remainder(yaw+drift,Tau);
        }
        delta=std::min(delta,1.22f-pitch);
        kick+=delta;pitch+=delta;
        auto& shot=events[shots%maxFX];
        shot=ShotFX{};
        shot.pose=pose();shot.birth=visualTime;shot.serial=shots;shot.gear=cfg.gear;shot.aim=focus;eject(shot);
        if(runner>=0){
            shot.impact=pt;shot.normal=ray*-1.f;shot.material=16;shot.plate=true;
        }else if(wall&&finish==27){shot.impact=from+ray*depth;shot.material=27;shot.normal=norm;
        }else if(cursor!=oldCursor){
            const auto& scar=scars[oldCursor];
            shot.plate=scar.target>=0;shot.normal=scar.normal;
            shot.impact=shot.plate?marks[scar.target].p+scar.at:scar.at;
            shot.material=int(scar.material);
        }
        if(!cells)reload();
    }
    void finish(){
        screen=Results;cancel();sound(Finished);
        if(seconds && score>best()){
            cfg.high(cfg.site,mode,seconds==60)=score;dirty=true;record=true;
        }
    }
    void advance(float dt){
        if(screen==Flight && dt>0){
            // Free camera keeps the game clock and player fixed, not the town.
            float elapsed=std::min(.25f,dt);
            visualTime+=elapsed;
            flyStep(elapsed);return;
        }
        if(screen==Inspect && dt>0){visualTime+=std::min(dt,.1f);return;}
        if(screen!=Live || !(dt>0))return;
        dt=std::min(dt,.25f);
        while(dt>.000001f && screen==Live){
            float d=std::min(.008333333f,dt);dt-=d;step(d);
        }
    }
    void step(float d) {
        visualTime+=d;clock+=d;
        if(seconds && clock+.0001f>=seconds){clock=float(seconds);finish();return;}
        moveSelf(d);
        focus=smooth(focus,zoom?1.f:0.f,14,d);
        burstPause=std::max(0.f,burstPause-d);
        float relax=cfg.gear==1?(burstPause>0?.49f:7.4f):6.f;
        float lateral=smooth(sideShift,0,relax,d);
        yaw=std::remainder(yaw+lateral-sideShift,Tau);sideShift=lateral;
        float next=smooth(kick,0,relax,d);pitch=cap(pitch+next-kick,-1.22f,1.22f);kick=next;
        for(float* t:{&flare,&wait,&hit,&stow})*t=std::max(0.f,*t-d);
        shellAudio();
        if(refill>0){
            float prev=refill;refill=std::max(0.f,refill-d);
            float seat=gun().fill*.234f;
            if(prev>seat&&refill<=seat)sound(Seat);
            if(!refill)cells=gun().cells;
        }
        if(cfg.site>=2){moveCrowd(d);vitality(d);}
        else for(int i=0;i<5;i++) {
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
        if(salvo>0 || (firing && gun().held))emitPulse();
    }
};
} // namespace Loft
