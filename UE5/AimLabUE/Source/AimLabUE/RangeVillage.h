// Included by RangeCore inside the Loft namespace. All distances and hit
// regions belong to the stylised game models, not to a real-world simulator.
constexpr int botCount=24, equipmentCount=8;
enum Region { HelmetZone, VestZone, BeltZone, ArmZone, LegZone, InnerRing, MiddleRing, OuterRing, Regions };
inline const char* zoneName(int z){
    static constexpr const char* labels[]={"头部","胸部","腹部","手臂","腿部","靶心","内环","外环"};
    return labels[z];
}
inline int pointsFor(int gear,int region){
    static constexpr int balance[equipmentCount][Regions]={
        {52,32,28,20,18,55,36,22},
        {65,41,34,26,23,68,44,27},
        {48,26,23,16,15,49,31,18},
        {38,22,19,15,13,42,25,16},
        {86,59,47,36,33,90,63,39},
        {48,30,24,19,16,52,35,21},
        {55,35,29,24,21,58,37,25},
        {100,100,100,100,100,100,100,100}
    };
    return balance[gear][region];
}
inline const char* shortName(int id){
    static const char* labels[]={"M4","AK","P9","S5","R8","B3","L6","M200"};
    return labels[id];
}
inline const char* arenaName(int site){
    return site==3?"潮汐岛":site==2?"松湾小镇":site?"穹顶靶馆":"红瓦庭院";
}
inline const char* townMode(int mode){
    static const char* names[]={"巡游","疾跑","跳跃","混合"};
    return names[mode];
}
struct Lot {float x,y,sx,sy;int floors;uint32_t tone;};
inline constexpr Lot homes[]={
    {1970,-1570,852,882,2,0xdcb886},{3170,1180,824,975,2,0xd98660},
    {-990,1630,835,874,2,0xe9cf9d},{1060,1930,824,755,2,0xb3c3ad},
    {-1370,-1340,798,972,2,0xc5946b},{170,-2130,860,736,2,0xdcaa82},
    {3840,-1810,720,915,2,0xefd5a2},{3960,-228,610,735,2,0xc5c1a2}
};
struct Cover {float x,y,sx,sy,h;};
inline constexpr Cover fences[]={
    {680,-934,570,46,158},{374,-1150,46,475,158},{1890,775,46,598,151},
    {2200,1050,610,46,151},{2890,-550,610,44,136},{142,1350,45,678,148},
    {-808,755,543,45,150},{-1640,204,44,640,161},{-34,-1370,720,45,132},
    {2295,-2128,674,47,148},{3130,2040,745,45,148},{-469,-485,375,48,125}
};
inline constexpr V groves[]={
    {526,-1094,792},{1277,-1564,790},{2429,-905,895},{2490,1208,830},{1738,618,695},
    {294,1274,864},{-883,908,730},{-1396,565,930},{-539,-641,788},{-744,-1710,800},
    {1703,2113,823},{3640,2011,852},{3654,-850,734},{-1805,-2230,946},{831,-1950,735}
};
constexpr float xlo=-2230,xhi=4520,ylo=-2750,yhi=2750;
inline bool intersects(V p,float x,float y,float sx,float sy,float pad){
    return std::abs(p.x-x)<sx*.5f+pad && std::abs(p.y-y)<sy*.5f+pad;
}
inline bool passable(V p,float pad=36.f){
    if(p.x<xlo+pad||p.x>xhi-pad||p.y<ylo+pad||p.y>yhi-pad)return false;
    for(auto a:homes)if(intersects(p,a.x,a.y,a.sx,a.sy,pad+18))return false;
    for(auto a:fences)if(intersects(p,a.x,a.y,a.sx,a.sy,pad+4))return false;
    for(auto a:groves)if(intersects(p,a.x,a.y,41,41,pad))return false;
    return true;
}
inline V slideTown(V p,V next,float pad){
    if(passable({next.x,p.y,0},pad))p.x=next.x;
    if(passable({p.x,next.y,0},pad))p.y=next.y;
    return p;
}
#include "RangeCoast.h"
// A stride starts at heel strike. During support the foot travels opposite
// the body so it stays planted. The return phases lift the heel before the toe.
struct StepPose {
    float fore=0,rise=0,tilt=0,arm=0;
    StepPose(float radians,float side,float run,float length){
        float cycle=radians/Tau+(side>0?.5f:0.f);
        cycle-=std::floor(cycle);
        float stance=.565f-.215f*run;
        float swing=cap((cycle-stance)/(1-stance),0,1);
        float lift=std::sin(swing*Tau*.5f);
        float forward=cap(cycle/stance,0,1);
        float ease=swing*swing*(3-2*swing);
        fore=(1.f-2*forward+2*ease)*length;
        rise=lift*(1.33f-.65f*swing)*(11.5f+16.8f*run);
        tilt=.15f*std::max(0.f,1-forward*5)-lift*(1.12f-swing)*(.75f+.49f*run)
               +.18f*std::max(0.f,(swing-.78f)/.22f);
        arm=std::cos((cycle+.07f)*Tau);
    }
};
struct Runner {
    V p,goal;
    int hp=100;
    float raised=0,aimPitch=0,kick=0;
    bool engaging=false;
    float flash=0,angle=0,stride=0,pace=250,z=0,vertical=0,jumpIn=1,rethink=0,reset=0,
          struck=0,turn=0,stay=0,groundSpeed=0,landing=0,tempo=1,phase=0,scan=0;
    V base()const{return p+V{0,0,z};}
};
struct Notice {
    V point;
    float birth=-2;
    int entity=-1,region=0,damage=0,hp=0;
};
struct Segment { V a,b;float radius;int part; };
struct RunRig {
    Segment parts[11];
    V foot[2],hand[2],chest,helmet,waist;
    Axes axes,body,rifle;
    V stock,muzzle;
    static constexpr float tip=82.f;
    V grip(float forward,float right,float up)const{
        return stock+rifle.apply({forward,right,up});
    }
    explicit RunRig(const Runner& r){
        float wave=std::sin(r.stride),flight=cap(r.z/51,0,1);
        float driving=cap(r.groundSpeed/312,0,1.34f);
        float run=cap((r.groundSpeed-174)/200,0,1);
        float amount=cap(driving*1.22f,0.f,1.05f)*(1-flight*.76f);
        float settle=r.landing, lean=.062f+.115f*driving+.15f*settle;
        axes=Axes::rotation(r.angle);
        body=axes.local(Axes::rotation(0,-lean-.10f*flight-.32f*r.struck,
                .019f*wave*amount-.133f*r.turn));
        V base=r.base();
        waist=base+axes.apply({-4*settle,1.16f*wave*amount+2*r.turn,90-2.16f*std::cos(2*r.stride)*amount-flight*8-11*settle});
        float breath=std::sin(r.phase)*(.48f-.32f*cap(driving,0,1))*(1-.6f*r.raised);
        chest=waist+body.u*(41+breath)+body.f*(.31f*breath);
        helmet=chest+body.u*14+axes.u*17+axes.f*(5.2f+driving)+axes.r*1.4f*r.scan;
        // One anchor chain drives the mesh, both palms and the projectile.
        float up=r.raised, carry=1-up;
        stock=chest+body.apply({5.5f+3.3f*up,14.f-3.9f*up,3+8.3f*up+1.9f*wave*amount})-axes.f*(2.55f*r.kick);
        rifle=axes.local(Axes::rotation(-.52f*carry,
                     (-.38f-.16f*run-.12f*flight+.055f*wave)*carry+up*r.aimPitch+.058f*r.kick,
                     -.15f*carry+.038f*r.turn));
        muzzle=grip(tip,0,0);
        helmet=helmet+axes.apply({2.9f*up,3.28f*up,-2.3f*up});
        parts[0]={helmet-body.u*3,helmet+body.u*6,14,HelmetZone};
        parts[1]={chest-body.u*10,chest+body.u*7,20,VestZone};
        parts[2]={waist,waist+body.u*19,16,BeltZone};
        for(int i=0;i<2;i++){
            float s=i?1.f:-1.f;
            StepPose step(r.stride,s,run,33+4*run);
            float swing=step.rise*amount;
            V shoulder=chest+body.r*(s*20.4f)+body.u*(6.8f+up*1.8f);
            hand[i]=i?grip(28,1,-7.1f):grip(51,-1.6f,-3.9f);
            V spanArm=hand[i]-shoulder;
            float arm2=std::max(.01f,spanArm.dot(spanArm));
            V out=axes.r*(s*(.53f+.23f*up))-axes.u+axes.f*(i?-.09f:.08f);
            V away=out-spanArm*(out.dot(spanArm)/arm2);
            float along=cap(.5f+(32.5f*32.5f-29.5f*29.5f)/(2*arm2),.46f,.64f);
            float bend=std::sqrt(std::max(4.f,32.5f*32.5f-arm2*along*along)/std::max(.01f,away.dot(away)));
            V elbow=shoulder+spanArm*along+away*bend;
            V hip=waist+axes.apply({0,s*9,0});
            foot[i]=base+axes.apply({step.fore*amount-3+flight*(s*24-12),s*(10+4*settle),8+swing+flight*21});
            V span=foot[i]-hip;
            float long2=std::max(1.f,span.dot(span));
            V pole=axes.f-span*(axes.f.dot(span)/long2);
            float flex=std::sqrt(std::max(.1f,44.6f*44.6f-.25f*long2)/std::max(.02f,pole.dot(pole)));
            V knee=(hip+foot[i])*.5f+pole*flex+axes.r*(s*1.8f);
            parts[3+i*4]={shoulder,elbow,9,ArmZone};
            parts[4+i*4]={elbow,hand[i],7,ArmZone};
            parts[5+i*4]={hip,knee,11,LegZone};
            parts[6+i*4]={knee,foot[i],8.7f,LegZone};
        }
    }
};
// Ray vs. swept spheres on this frame's animated joints.
inline bool selectLimb(V eye,V ray,const Segment& seg,float& t){
    V u=seg.b-seg.a,p=eye-seg.a;
    float uu=u.dot(u),ur=u.dot(ray),up=u.dot(p),rr=ray.dot(ray),rp=ray.dot(p);
    float a=uu*rr-ur*ur,b=uu*rp-up*ur,c=uu*(p.dot(p)-seg.radius*seg.radius)-up*up;
    float h=b*b-a*c;
    bool result=false;
    if(h>=0 && a>.0001f){
        float d=(-b-std::sqrt(h))/a, v=up+d*ur;
        if(v>0&&v<uu&&d>3&&d<t){t=d;result=true;}
    }
    for(V center:{seg.a,seg.b}){
        V q=eye-center;float k=q.dot(ray),det=k*k-rr*(q.dot(q)-seg.radius*seg.radius);
        if(det>=0){float d=(-k-std::sqrt(det))/rr;if(d>3&&d<t){t=d;result=true;}}
    }
    return result;
}
