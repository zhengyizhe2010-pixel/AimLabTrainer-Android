#pragma once
#include "RangeCore.h"
#include <vector>

namespace Loft {
// Each solid can be submitted as an Unreal instance or expanded to GL triangles.
// Cylinder local Z is its axis. Luminous pieces have an independent material ID.
struct SurfaceVertex{V p,n;uint32_t tint;};
struct Scene {
    std::vector<SurfaceVertex> triangles;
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
    // Tilted roof planes are built out of tapering battens with round ridge caps.
    uint32_t spin=2156191u;
    float rand01(){spin=1664525*spin+1013904223;return float(spin>>8)/16777216.f;}
    static V unitV(V d){return d*(1/std::max(.00001f,std::sqrt(d.dot(d))));}
    static Axes normalAxes(V n){
        V a=unitV((std::abs(n.z)<.88f?V{0,0,1}:V{0,1,0}).cross(n));
        return {a,n.cross(a),n};
    }
    void rod(V a,V b,float dia,uint32_t color){
        auto d=b-a;tube((a+b)*.5f,dia,std::sqrt(d.dot(d)),color,normalAxes(unitV(d)));
    }
    void oval(V p,V size,uint32_t color,Axes a={}){
        solids.push_back({root+frame.apply(p),size,frame.local(a),color,false,false,true});
    }
    void hip(float x,float y,float z,float w,float depth,float rise,uint32_t shade){
        float half=.5f*std::min(w,depth);
        int steps=int(half/30)+1;
        float run=half/steps,dh=rise/steps;
        float ang=std::atan2(dh,run),len=std::sqrt(run*run+dh*dh);
        for(int j=0;j<steps;j++){
            float t=(j+.5f)*run,H=z+dh*(j+.5f);
            for(float side:{-1.f,1.f}){
                float X=x+side*(depth*.5f-t),Y=y+side*(w*.5f-t);
                box({X,y,H},{len+3,w-2*t+run+1,5},shade,Axes::rotation(0,-ang*side));
                box({x,Y,H},{depth-2*t+run+1,len+3,5},shade,Axes::rotation(0,0,-ang*side));
            }
        }
        for(float a:{-1.f,1.f})for(float b:{-1.f,1.f}){
            V low{x+a*depth*.5f,y+b*w*.5f,z+3};
            V high{x+a*(depth*.5f-half),y+b*(w*.5f-half),z+rise+4};
            rod(low,high,15,0xa95531);
        }
        if(w>depth)rod({x,y-(w-depth)*.5f,z+rise+3},{x,y+(w-depth)*.5f,z+rise+3},19,0x98422a);
        if(w<depth)rod({x-(depth-w)*.5f,y,z+rise+3},{x+(depth-w)*.5f,y,z+rise+3},19,0xa84c2f);
        box({x,y,z-10},{depth-7,w-7,14},Timber|0x684936);
        box({x,y,z-19},{depth-25,w-25,7},Stone|0xf0d6b4);
        box({x,y,z-25},{depth-54,w-54,8},0x755943);
        for(float a:{-1.f,1.f}){
            rod({x+a*depth*.5f,y-w*.5f,z-4},{x+a*depth*.5f,y+w*.5f,z-4},11,0x454643);
            rod({x-depth*.5f,y+a*w*.5f,z-4},{x+depth*.5f,y+a*w*.5f,z-4},11,0x474745);
        }
    }
    void window(float x,float y,float z,float w,float h,bool shutters,bool plants=false){
        constexpr uint32_t trim=Stone|0xdacdb6,white=0xe9e3cf,iron=0x343832;
        box({x-1,y,z},{8,w+22,h+22},trim);
        box({x-6,y,z},{7,w+4,h+5},0x423c35);
        for(float s:{-1.f,1.f}){
            box({x-12,y+s*w*.247f,z},{7,w*.473f,h-6},Glass|0x395365);
            box({x-17,y+s*(w*.5f-2),z},{7,5,h+3},white);
            box({x-17,y,z+s*h*.49f},{8,w+6,5},white);
            if(shutters){
                const float c=y+s*(w*.72f+10);
                box({x-9,c,z},{13,w*.41f,h+4},Slats|0x385757);
                for(float d:{-1.f,1.f}){
                    box({x-17,c+w*.176f*d,z},{5,6,h+5},0x44605b);
                    box({x-19,c,z+h*.44f*d},{5,w*.4f,8},0x45605a);
                    box({x-20,c-s*w*.115f,z+h*.31f*d},{5,18,4},iron);
                }
            }
        }
        box({x-17,y,z},{7,6,h+4},white);
        box({x-16,y,z+h*.29f},{5,w,3},white);
        box({x-17,y,z-h*.5f-9},{44,w+34,10},trim);
        box({x-10,y,z+h*.5f+13},{23,w+26,8},trim);
        if(plants){
            float Z=z-h*.5f;
            box({x-31,y,Z+7},{22,w*.82f,22},Timber|0x915438);
            for(int i=0;i<11;i++){
                float Y=y+(i-5)*w*.075f;
                oval({x-35,Y,Z+24+rand01()*6},{25,21,19},Leaves|0x527238);
                oval({x-43,Y+rand01()*6,Z+31+rand01()*8},{10,11,10},i%3?0xdb5448:0xffdc8f);
            }
        }
    }
    void drain(float x,float y,float z){
        rod({x,y,29},{x,y,z-42},10,0x5e6259);
        rod({x,y,z-42},{x-32,y,z-6},11,0x515650);
        rod({x,y,29},{x-15,y,10},11,0x4b4d48);
        for(int i=0;i<4;i++)tube({x,y,72.f+i*152},14,6,0x343735);
    }
    void bush(float x,float y,float z,float w,float h){
        constexpr uint32_t tones[]={0x5f7838,0x829847,0x4a642e,0x485e35,0x7a873e};
        for(int i=0;i<11;i++){
            float a=Tau*i/11;
            oval({x+w*std::cos(a)*.31f,y+w*std::sin(a)*.3f,z+h*(.38f+rand01()*.4f)},
                 {w*.66f,w*.55f,h*(.42f+rand01()*.51f)},Leaves|tones[i%5],Axes::rotation(a,.24f));
        }
    }
    void tree(float x,float y,float height,bool slim){
        float w=height*(slim?.17f:.53f);
        rod({x,y,-20},{x+23,y,height*.78f},height*.054f,Trunk|0x625039);
        for(int i=0;i<11;i++){
            float phi=i*2.4f;
            V top={x+24+w*.45f*std::cos(phi),y+w*.46f*std::sin(phi),height*(.47f+i*.043f)};
            rod({x,y,height*(.22f+i*.035f)},top,height*.024f,Trunk|0x4d4030);
            for(int j=0;j<6;j++){
                float f=rand01();
                uint32_t col=slim? (j%2?0x314e34:0x4f6a3e):(j%3==0?0x638639:j%3==1?0x42602d:0x93a447);
                V o=top+V{(f-.5f)*w,(rand01()-.5f)*w,rand01()*.15f*height};
                oval(o,{w*(.46f+rand01()*.4f),w*.57f,height*(slim?.34f:.235f)},col|Leaves,Axes::rotation(phi,.16f));
            }
        }
    }
    void villa(){
        constexpr uint32_t wall=Plaster|0xe6d4b6,brick=Brick|0xad7658,trim=Stone|0xe2ceb4;
        // Main building, projecting east wing and an open single-storey garage.
        auto wing=[&](float x,float y,float w,float d,float z,float rise){
            box({x+d*.5f,y,157},{d,w,316},brick);
            box({x+d*.5f,y,306},{d+28,w+29,16},trim);
            box({x+d*.5f,y,319},{d+7,w+8,9},0x765b44);
            box({x+d*.5f,y,316+(z-328)*.5f},{d-3,w-2,z-317},wall);
            box({x+d*.5f,y,17},{d+8,w+6,34},Stone|0x766854);
            hip(x+d*.5f,y,z,w+91,d+91,rise,Tile|0xb75d38);
        };
        wing(1690,-270,1550,866,635,334);
        wing(1382,715,884,1160,608,311);
        window(1690,-827,466,134,165,false);
        window(1690,-545,466,131,164,false);
        window(1690,-254,466,137,164,true,true);
        window(1690,85,466,129,164,false);
        window(1690,-283,167,160,146,false);
        window(1382,567,455,160,169,true,true);
        window(1382,940,455,134,169,false);
        window(1382,573,166,152,154,false);
        window(1382,943,166,126,154,true);
        for(float j:{300.f,1120.f})drain(1372,j,591);
        drain(1680,240,615);
        root={1382,273,0};frame=Axes::rotation(Tau/4);
        window(0,-150,462,96,139,false);
        root={};frame={};
        // Finish the other elevations for flights around the house.
        root={2556,-270,0};frame=Axes::rotation(Tau/2);
        for(int i=-2;i<=2;i++)window(0,264.f*i,463,118,148,i==0);
        for(float y:{-372.f,0.f,372.f})window(0,y,152,133,134,false);
        root={2122,-1045,0};frame=Axes::rotation(Tau/4);
        for(float y:{-181.f,181.f})window(0,y,460,116,143,true);
        root={1954,1157,0};frame=Axes::rotation(-Tau/4);
        for(float y:{-310.f,0.f,310.f}){
            window(0,y,454,114,151,false);
            window(0,y,155,116,136,y==0);
        }
        root={};frame={};
        box({1997,-659,904},{102,100,211},brick);
        box({1997,-659,1006},{116,118,17},trim);
        for(float k:{-1.f,1.f})tube({1997,-659+24*k,1037},33,50,0x965134);
        // Inset entrance, recessed panels, sun hood and sconces.
        box({1678,63,141},{32,194,291},trim);
        box({1655,63,133},{23,166,264},Timber|0x443529);
        for(int j=0;j<9;j++)box({1640,63.f+(j-4)*16,140},{13,15,229},Timber|0x69503c);
        box({1630,63,225},{9,128,49},Glass|0x274453);
        for(int j=-2;j<=2;j++)box({1623,63.f+25*j,225},{6,4,55},0x49382e);
        box({1628,12,125},{11,5,45},0xc29e63);
        box({1605,63,299},{179,275,17},Timber|0x664333,Axes::rotation(0,.125f));
        box({1605,63,311},{184,286,8},Tile|0xae5933,Axes::rotation(0,.125f));
        for(int j=0;j<3;j++)box({1544.f+37*j,63,4.f+j*7},{99,271.f-j*12,10},trim);
        for(float y:{-75.f,195.f}){
            box({1668,y,208},{49,9,8},0x392c20);box({1643,y,189},{22,20,39},0xffdfa1,{},true);
            for(float a:{-1.f,1.f})box({1643,y,189+a*21},{33,32,7},0x3b3028);
        }
        // The opening is deep enough for the interior to exhibit parallax.
        for(float s:{-1.f,1.f}){
            box({1424,-804+303*s,152},{573,53,305},brick);
            box({1150,-804+276*s,143},{74,88,286},brick);
            box({1111,-804+232*s,133},{14,11,265},0x675d4e);
            box({1425,-804+300*s,334},{584,47,83},wall);
        }
        box({1420,-804,291},{600,663,35},Stone|0x9e947c);
        box({1132,-804,333},{44,653,81},wall);
        box({1129,-804,379},{58,673,13},trim);
        box({1112,-804,274},{42,678,24},0x62543d);
        box({1114,-804,255},{15,481,19},Slats|0x837b6d);
        box({1410,-804,4},{594,551,10},Stone|0x716e63);
        box({1663,-804,128},{25,533,265},Plaster|0x8c8676);
        for(int j=0;j<6;j++)box({1641,-804,31.f+j*40},{18,530,3},0x544d43);
        for(int i=0;i<3;i++){
            box({1520.f+i*48,-630,51.f+i*33},{73,84,102.f+i*66},Timber|0x6a5239);
            tube({1419.f+i*39,-965,32.f+i*14},68,64.f+i*28,Steel|0x35434a);
        }
        box({1104,-803,294},{14,116,10},0xffe6b3,{},true);
        drain(1102,-1095,272);
        // Slatted garage header, side guides, utility meter and rain guards.
        for(int k=0;k<5;k++)box({1101,-804,251.f-k*6.2f},{11,463,5.81f},Steel|0x797872);
        for(float s:{-1.f,1.f}){
            box({1101,-804+s*231,116},{16,9,230},Steel|0x44433d);
            box({1100,-804+s*264,188},{19,22,41},Steel|0x282b28);
            box({1092,-804+s*264,186},{12,14,23},0xffedce,{},true);
            for(int i=0;i<3;i++)box({1084,-804+s*264,176.f+i*10},{2.9f,18,2.2f},Steel|0x484038);
            rod({1664,63+131*s,216},{1543,63+131*s,282},6.13f,Timber|0x544030);
        }
        box({1356,389,146},{24,49,83},Steel|0x827e69);
        box({1343,390,146},{6,45,77},Steel|0x9a998a);
        box({1339,390,163},{3,22,15},Glass|0x344647);
        rod({1350,371,111},{1350,371,11},5,Steel|0x605a50);
        for(int i=0;i<4;i++)box({1339,390,119.f+i*4},{4,27,2},Steel|0x605e54);
        for(float y:{567.f,940.f}){
            rod({1337,y-89,392},{1337,y+89,392},3.7f,Steel|0x343d39);
            for(int i=0;i<10;i++)rod({1337,y-87+i*19.28f,374},{1337,y-87+i*19.28f,393},1.76f,Steel|0x454c48);
        }
        for(int i=0;i<4;i++){
            float y=-428.f+i*50;
            tube({1615,y,36},56,69,0x985131);
            tube({1615,y,67},63,11,0xb5744b);
            bush(1615,y,64,61,67);
        }
        for(float y:{371.f,1102.f}){
            box({1307,y,29},{98,110,60},Stone|0xc8ab83);
            bush(1307,y,59,118,132);
        }
    }
    #include "RangeStudio.inl"
    #include "RangeTown.inl"
    #include "RangeRunners.inl"
    void hall(int site=0){
        if(site==1){studio();return;}
        if(site==2){town();return;}
        triangles.clear();solids.clear();spin=2156191u;solids.reserve(2600);frame={};root={};
        // Keep grass outside the paved rectangle. A single horizon-sized quad
        // under the paving used to win depth tests on some mobile renderers.
        auto lawn=[&](float left,float right,float bottom,float top,float elevation){
            box({(left+right)*.5f,(bottom+top)*.5f,elevation-25.f},
                {right-left,top-bottom,50.f},Lawn|0x646f41);
        };
        lawn(-4400,-762,-4400,4400,-4);
        lawn(1678,4400,-4400,4400,-4);
        lawn(-762,1678,-4400,-912,-4);
        lawn(-762,1678,912,4400,-4);
        lawn(-40000,-4400,-40000,40000,-27);
        lawn(4400,40000,-40000,40000,-27);
        lawn(-4400,4400,-40000,-4400,-27);
        lawn(-4400,4400,4400,40000,-27);
        box({458,0,-10},{2440,1824,20},Paving|0xbcb5a3);
        villa();
        for(float side:{-1.f,1.f}){
            float y=side*1080;
            box({330,y,70},{2400,45,140},Plaster|0xd7c4a7);
            box({330,y,141},{2420,61,12},Stone|0xdbc7aa);
            box({260,side*915,4},{2110,23,13},Stone|0x978e7f);
            for(int j=0;j<8;j++){
                float x=-694+270.f*j;
                box({x,y,101},{74,71,207},Brick|0xa57455);
                box({x,y,209},{89,89,14},Stone|0xe3cdb0);
                box({x+132,y,165},{223,14,51},Timber|0x65513b);
                bush(x+109,side*1001,0,139,91+rand01()*78);
            }
            for(int j=0;j<3;j++)tree(-340+j*669,side*(1332+j*122),597.f+rand01()*393,j!=2);
            // Distant neighboring villas.
            for(int j=0;j<4;j++){
                float x=-1443+888.f*j,X=x+rand01()*112,Y=side*(2100+388*rand01()),z=328+rand01()*299;
                box({X,Y,z*.5f},{837,632,z},Plaster|(j%2?0xe4c591:0xd4c4a9));
                hip(X,Y,z+14,731,919,144,Tile|0x9d5a3e);
                for(int w=-1;w<=1;w++)box({X+w*223,Y-322*side,z-123},{91,24,146},Glass|0x354553);
            }
            // A narrow lane, garden paths and grass verges on each side.
            box({555,side*1550,.04f},{4440,386,1},Stone|0x797970);
            for(float shift:{-1.f,1.f})
                box({555,side*(1550+184*shift),3},{4440,17,9},Stone|0xc0b197);
            for(int j=0;j<17;j++){
                float a=(j+rand01()*.38f)*Tau/17.f;
                float d=5600+rand01()*2110;
                oval({d*std::cos(a),d*std::sin(a),-515},
                     {3780,3120,1845+rand01()*1642},j%2?0x516757:0x687b60,Axes::rotation(a+.56f));
            }
        }
        box({-680,0,113},{38,2190,226},Brick|0xad7658);
        box({-680,0,225},{66,2215,17},Stone|0xbfad91);
        for(int j=-3;j<=3;j++)tree(-990+rand01()*85,j*346.f,674+rand01()*302,j%2==0);
        for(int j=0;j<2;j++)tree(1480,-1400-j*345,768.f+j*211,j==1);
        tree(1661,1350,1011,false);
        for(float y:{-604.f,604.f}){
            box({524,y,.42f},{11,478,.75f},0xe7d3a6);
            for(int k=-3;k<=3;k++)box({524,y+57*k,1.2f},{12,23,.39f},0x976e39,Axes::rotation(.26f));
        }
        for(int j=-2;j<=2;j++){
            float y=j*289.f;
            box({985,y,1},{549,11,2},Steel|0x474743);
            box({985,y,2},{549,2,1},0xc3b083);
        }
        // Walking paths and clusters of conifers beyond the courtyard.
        for(float x:{-1740.f,2870.f}){
            box({x,0,0},{271,3520,1},Paving|0x9b957c);
            for(float k:{-1.f,1.f})box({x+k*138,0,2},{12,3518,7},Stone|0xbfac98);
            for(int row=-2;row<=2;row++){
                float y=row*622.f+rand01()*150;
                tree(x+(x<0?-403:412),y,536.f+rand01()*349,true);
            }
        }
        box({0,0,0},{11800,11800,11800},Sky|0x9fc3d9);
    }
    void impressions(const Course& c){
        for(int i=0;i<c.count;i++){
            const auto& scar=c.scars[i];
            V point=scar.at;
            if(scar.target>=0){
                const Marker& mark=c.marks[scar.target];
                if(!mark.visible && (c.mode==Reflex || mark.down<.25f))continue;
                point=mark.p+scar.at;
            }
            Axes a=normalAxes(scar.normal);
            float w=scar.width;
            uint32_t edge=scar.target>=0?0xefd6ab:scar.material==2?0x935037:0x998677;
            float lift=.64f+float(i%5)*.072f;
            tube(point+scar.normal*lift,w*1.27f,.19f,edge,a);
            tube(point+scar.normal*(lift+.16f),w,.17f,Ash|0x291c15,a);
            tube(point+scar.normal*(lift+.28f),w*.56f,.16f,0x0f0e0c,a);
            for(int k=0;k<3;k++){
                float phase=i*4.71f+k*2.15f;
                V d=a.f*std::cos(phase)+a.r*std::sin(phase);
                box(point+d*(w*.58f)+scar.normal*(lift+.19f),
                    {w*(k==0?.58f:.27f),w*.13f,.16f},0x493325,a.local(Axes::rotation(phase)));
            }
        }
    }
    void targets(const Course& c){
        triangles.clear();solids.clear();
        root={};frame={};
        // Keep the wardrobe stage isolated even if a runner paused right
        // at the inspection origin. The simulation is resumed on return.
        if(c.screen==Inspect)return;
        if(c.cfg.site==2){
            V camera=c.eye(),axis=c.view().f;
            for(int i=0;i<botCount;i++)if(c.crowd[i].hp){
                V separation=c.crowd[i].base()+V{0,0,113}-camera;
                float z=separation.dot(axis);
                if(c.screen!=Flight&&c.thirdPerson()&&z<(c.head()-camera).dot(axis)-32&&z>=-55 &&
                   std::abs(separation.dot(c.view().r))<46)continue;
                runner(c.crowd[i],i,camera,axis,c.screen==Flight);
            }
        }
        Axes facing=Axes::rotation(0,Tau/4);
        if(c.cfg.site!=2)for(int i=0;i<5;i++){
            const auto& m=c.marks[i];
            V b=m.p;b.z=10;
            tube(b,99,12,0x243038);tube(b+V{0,0,8},74,6,0x67706b);
            if(!m.visible && (c.mode==Reflex||m.down<.25f))continue;
            box({b.x+11,b.y,m.p.z*.5f},{16,12,m.p.z},0x253541);
            box({b.x+2,b.y,m.p.z*.5f},{2,3,m.p.z-58},0xd99341,{},false);
            auto face=[&](float offset,float radius,float thick,uint32_t color,bool light=false){
                tube(m.p+V{offset,0,0},m.radius*radius*2,thick,color,facing,light);
            };
            face(8,1.08f,12,0x202f37);
            face(2,1.f,3,0xeb5c37,false);
            face(.2f,.92f,2,0x412e2f);
            face(-1,.805f,1.7f,0xe9593e);
            face(-2,.62f,1.2f,0xffebce,true);
            face(-3,.545f,1.1f,0xb9382c);
            face(-4,.35f,1.4f,0xfc7140,true);
            face(-5,.225f,1.3f,0x482721,false);
        }
        impressions(c);
        for(const auto& fx:c.events)if(fx.serial)fragments(fx,c.visualTime-fx.birth);
    }
    void casing(const ShotFX& fx,float t){
        if(t<0||t>.52f)return;
        bool small=fx.gear==2;
        V speed=fx.pose.frame.apply({-22.f+fx.rnd(0)*33,115.f+fx.rnd(2)*48,128.f+fx.rnd(1)*55});
        V p=fx.pose.side+speed*t-V{0,0,515*t*t};
        float len=small?1.87f:2.94f;
        Axes a=fx.pose.frame.local(Axes::rotation(t*25+fx.rnd(4),Tau*.20f+t*(20+37*fx.rnd(3)),t*13));
        V end=a.u*(len*.5f);
        tube(p,1.04f,len,Brass|0xae742b,a);
        tube(p-end,1.17f,.20f,Brass|0xc18b3d,a);
        tube(p-end+a.u*.28f,1.05f,.13f,0x603c16,a);
        tube(p+end,1.08f,.13f,Brass|0xdcbc76,a);
        tube(p+end+a.u*.092f,.84f,.097f,0x230e04,a);
    }
    void fragments(const ShotFX& fx,float t){
        if(t<0||t>.42f||fx.material<0)return;
        Axes plane=normalAxes(fx.normal);
        bool metal=fx.plate||fx.material==12;
        for(int i=0;i<(metal?6:12);i++){
            float q=fx.rnd(47+i)*Tau,u=t+.005f,life=.15f+.24f*fx.rnd(27+i);
            if(u>=life)continue;
            float v=22+fx.rnd(64+i)*157;
            V vec=plane.apply({std::sin(q)*v,std::cos(q)*v,42.f+fx.rnd(83+i)*131.f});
            V p=fx.impact+vec*u-V{0,0,402*u*u};
            if((p-fx.impact).dot(fx.normal)<0)continue;
            uint32_t tint=metal?0xffc960:(fx.material==2?0xaa5137:fx.material==7?0xbf8446:0xcaba9e);
            float size=(.88f+fx.rnd(114+i)*2.55f)*(1-u/life);
            box(p,V{1.5f,.68f,1}*size,tint,Axes::rotation(q+t*19,t*29,t*6),metal&&t<.08f);
        }
    }
    void operatorMesh(const Course&);
    void gloveMesh(const Course&);
    // Art-directed view models, built in camera space. No game assets are imported.
    void handheld(const Course& c,bool withOperator=true){
        triangles.clear();solids.clear();
        bool ak=c.cfg.gear==1,pistol=c.cfg.gear==2;
        const auto v=c.pose();root=v.root;frame=v.frame;
        const float recoil=cap(c.flare/.07f,0,1);
        constexpr uint32_t black=Steel|0x161b1e,gunmetal=Steel|0x363b40,
            iron=Steel|0x52585b,bright=Steel|0x92938f,grip=Rubber|0x262829,
            walnut=Timber|0x99502e;
        const Axes axis=Axes::rotation(0,Tau/4);
        auto barrel=[&](float a,float b,float radius,float H,uint32_t tint){
            tube({(a+b)*.5f,0,H},radius*2,b-a,tint,axis);
        };
        auto bevel=[&](float a,float b,float w,float h,float center,uint32_t color){
            float m=(a+b)*.5f;
            box({m,0,center},{b-a,w-.61f,h},color);
            box({m,0,center},{b-a,w,h-.68f},color);
            for(float s:{-1.f,1.f})for(float d:{-1.f,1.f})
                box({m,s*(w*.5f-.285f),center+d*(h*.5f-.282f)},
                    {b-a,.70f,.39f},color,Axes::rotation(0,0,-s*d*.785f));
        };
        auto bolt=[&](float a,float b,float h,float r){
            tube({a,b,h},r,.21f,iron,Axes::rotation(0,0,Tau/4));
            box({a,b-.126f,h},{r*.62f,.029f,.126f},black,Axes::rotation(0,-.77f));
        };
        auto ridges=[&](int n,float begin,float width,float length,float high){
            box({begin+length*(n-1)*.5f,0,high-.2f},{length*n,width-.38f,.42f},black);
            for(int i=0;i<n;i++){
                float px=begin+length*i;
                box({px,0,high},{.66f*length,width,.43f},gunmetal);
                box({px-.26f*length,0,high+.211f},{.06f,width-.08f,.048f},iron);
            }
        };
        const bool external=c.thirdPerson();
        box({1,0,-5.4f},{5.9f,4.4f,10},grip,Axes::rotation(0,.26f));
        float tip=c.muzzleLength();
        if(pistol){
            bevel(-4.1f,14.7f,4.01f,2.75f,-1.16f,grip);
            barrel(12.7f,tip,1.05f,1.72f,black);
            size_t slide=solids.size();
            bevel(-4.6f,15.2f,4.52f,3.74f,1.5f,gunmetal);
            box({7.65f,-.42f,3.38f},{4.5f,2.13f,.14f},black);
            box({7.8f,-.32f,3.436f},{3.7f,1.75f,.09f},iron);
            box({-4.73f,0,1.38f},{.47f,3.12f,2.86f},black);
            for(int j=0;j<9;j++)box({-5,0,.43f+j*.244f},{.13f,2.75f,.114f},gunmetal);
            for(float s:{-1.f,1.f}){
                for(int j=0;j<7;j++)box({-3.74f+j*.57f,s*2.27f,1.53f},{.27f,.134f,2.56f},black,Axes::rotation(0,-.16f));
                for(int j=0;j<4;j++)box({10.3f+j*.81f,s*2.27f,1.53f},{.38f,.134f,2.69f},black,Axes::rotation(0,-.16f));
                box({-3.7f,s*1.45f,4.13f},{1.67f,1.28f,1.59f},black);
                tube({-4.62f,s*1.39f,4.52f},.44f,.18f,0xf3edd2,axis,true);
                box({-1,s*2.28f,-.55f},{4.24f,.42f,.81f},iron);
            }
            box({14.4f,0,4.13f},{1.08f,.68f,1.57f},black);
            tube({13.77f,0,4.64f},.395f,.19f,0xff9151,axis,true);
            for(size_t i=slide;i<solids.size();i++){
                solids[i].p=solids[i].p-frame.f*(recoil*1.9f);
            }
            bolt(3,-2.05f,-1.12f,.73f);
        }else if(c.cfg.gear>=3){
            bool compact=c.cfg.gear==3;
            uint32_t coat=Steel|(compact?0x305e63:0xa88356),accent=c.gun().accent;
            float end=compact?29.f:39.f;
            bevel(-10,14,6.01f,6.48f,.22f,coat);
            bevel(-11,7,5.46f,3.29f,-1.67f,grip);
            bevel(13,end,5.68f,5.04f,.95f,compact?gunmetal:coat);
            barrel(end-1,tip,1.18f,1.1f,black);
            barrel(tip-(compact?7.f:13.f),tip-.3f,2.13f,1.1f,gunmetal);
            for(int k=0;k<5;k++)barrel(tip-1.17f-k,tip-.77f-k,2.2f,1.1f,black);
            bevel(-25,-18,4.87f,compact?6.f:8.f,-1.5f,grip);
            for(float s:{-1.f,1.f}){
                bar({-21,s*1.7f,1},{-9,s*1.7f,2},1.32f,1.31f,iron);
                bar({-21,s*1.7f,-3},{-9,s*1.7f,-1},1.32f,1.31f,iron);
                box({1,s*3.064f,1.11f},{17,.34f,2.23f},black);
                box({-1.4f,s*3.32f,1.52f},{11.3f,.21f,.34f},bright);
                for(int j=0;j<5;j++)box({-8.f+j*.84f,s*3.11f,-1.22f},{.46f,.35f,1.71f},grip,Axes::rotation(0,.26f));
                for(int j=0;j<(compact?6:10);j++)box({15+2.29f*j,s*2.83f,1.51f},{1.39f,.38f,2.21f},black,Axes::rotation(0,.32f));
                for(int j=0;j<3;j++)box({3.f+j*1.43f,s*3.15f,-1.67f},{.73f,.36f,1.47f},accent,Axes::rotation(0,.54f));
                for(float x:{-9.f,9.f,13.f,end-1})bolt(x,s*3.f,1.72f,.51f);
            }
            float mag=compact?14:8;
            box({8,0,-mag*.54f-3},{compact?4.2f:9.f,4.29f,mag+3},grip,Axes::rotation(0,compact?-.11f:.07f));
            box({compact?7.2f:8.3f,0,-4-mag},{compact?5.f:9.32f,4.7f,1.6f},coat);
            ridges(compact?21:30,-9,3.36f,1.52f,3.88f);
            bevel(-6,9,4.22f,1.26f,4.49f,black);
            if(compact){
                for(float side:{-1.f,1.f}){
                    rod({1,side*2.81f,5.1f},{1,side*2.81f,10.41f},.89f,gunmetal);
                    bar({1,side*2.81f,10.41f},{1,side*1.69f,11.41f},.97f,.74f,black);
                    box({1.86f,side*2.86f,5.5f},{4,.96f,1.88f},black);
                    box({.21f,side*2.74f,6.23f},{.21f,.72f,.52f},accent);
                }
                bar({1,-1.69f,11.41f},{1,1.69f,11.41f},1.07f,.72f,black);
            }else{
                auto optic=[](int i,float x,float r){float a=i*Tau/26.f;return V{x,r*std::cos(a),8.1f+r*std::sin(a)};};
                for(int i=0;i<26;i++){
                    for(float x:{-7.f,-6.f,8.f,11.f})rod(optic(i,x,3.89f),optic(i+1,x,3.89f),.91f,x==8?coat:black);
                    bar(optic(i,-6.9f,3.95f),optic(i,11,3.95f),1.14f,.69f,i%3?gunmetal:black);
                }
                tube({2,0,12.53f},3.98f,1.83f,grip);
                tube({2,0,13.22f},4.02f,.22f,accent);
                for(int i=0;i<10;i++)box({-5.5f+i*.55f,-4.19f,8.1f},{.25f,.51f,.86f},iron);
            }
        }else{
            bevel(-9,14,5.54f,5.94f,-.11f,ak?gunmetal:black);
            bevel(-9.8f,3,5.76f,3.2f,-1.22f,black);
            barrel(-19,-8,2.67f,.4f,black);
            // Rounded shoulder pad, stamped hardware and beveled cheeks.
            bevel(-26,-15,5.62f,5.2f,.4f,ak?walnut:gunmetal);
            bevel(-27.8f,-25,5.86f,10.54f,-1.9f,grip);
            bar({-24,0,-5},{-12,0,-.84f},4.15f,2.45f,ak?walnut:black);
            for(int k=0;k<5;k++)box({-26.4f,0,-5.5f+k*1.91f},{3.31f,5.88f,.32f},grip);
            for(int k=0;k<3;k++)bolt(-21+3*k,-2.87f,.61f,.66f);
            tube({-5.74f,-3.09f,1.74f},1.24f,.33f,bright,Axes::rotation(.0f,.0f,Tau*.25f));
            for(int i=0;i<5;i++)box({-7.3f+.65f*i,-2.805f,-1.83f},{.35f,.086f,.48f},iron);
            box({-2.73f,2.78f,1.14f},{11.9f,.32f,1.74f},grip);
            box({1.02f-recoil*5.7f,3.18f,1.2f},{4.81f,.52f,1.54f},iron);
            barrel(-16,-10.8f,2.94f,.4f,grip);
            for(int j=0;j<5;j++)barrel(-11.2f-j*.55f,-11.f-j*.55f,3.03f,.4f,gunmetal);
            for(int i=0;i<3;i++)bolt(-3.f+i*4.7f,-2.84f,.54f,.78f);
            box({7,-2.83f,-.97f},{5,.31f,1.38f},iron);
            for(int j=0;j<6;j++)box({5.18f+j*.65f,-3.009f,-.97f},{.27f,.13f,1.28f},black);
            for(int j=0;j<3;j++)box({.75f,-2.848f,-.69f-.281f*j},{2.8f-.65f*j,.115f,.103f},bright);
            box({-1.32f-recoil*3,-2.92f,-.8f},{2.4f,.47f,.54f},gunmetal,Axes::rotation(0,-.32f));
            box({-1.32f-recoil*3,-3.21f,-.78f},{.4f,.12f,.28f},0xaf4e32);
            // Inset side panels, enamel index marks and worn edge highlights.
            for(float s:{-1.f,1.f}){
                box({1.18f,2.81f*s,1.31f},{11.97f,.15f,1.04f},black);
                box({.2f,2.914f*s,1.64f},{9.71f,.083f,.107f},iron);
                box({1.03f,2.934f*s,1.22f},{6.09f,.072f,.42f},gunmetal);
                for(int j=0;j<8;j++){
                    float q=-2.83f+.59f*j;
                    box({q,3.021f*s,1.25f},{.19f,.055f,.41f},j==0?0xb7b6aa:iron,Axes::rotation(0,.23f));
                }
                for(float q:{-5.62f,6.11f,10.07f}){
                    tube({q,2.99f*s,1.39f},.89f,.32f,black,Axes::rotation(0,0,Tau/4));
                    tube({q,3.14f*s,1.39f},.572f,.1f,iron,Axes::rotation(0,0,Tau/4));
                    box({q,3.21f*s,1.39f},{.39f,.08f,.09f},black,Axes::rotation(0,.67f));
                }
                box({-7.79f,s*2.755f,2.51f},{2.54f,.119f,.219f},ak?0xe5b776:0x84bfc2);
            }
            for(int i=0;i<(ak?6:3);i++){
                float t=i*.188f;
                box({9+(ak?5*t*t:0),0,-3-i*1.98f},{7.2f,4.56f,2.68f},grip,Axes::rotation(0,ak?t*.49f:.17f));
                for(int j=0;j<4;j++)box({6.3f+j*1.7f+(ak?5*t*t:0),-2.32f,-3-i*1.98f},
                    {.64f,.3f,2.46f},black,Axes::rotation(0,ak?t*.49f:.17f));
            }
            barrel(24,tip-2,1.14f,1.1f,iron);
            barrel(37,40,1.64f,1.1f,black);
            barrel(tip-5,tip,1.53f,1.1f,black);
            for(int j=0;j<3;j++)barrel(tip-4.8f+j*.68f,tip-4.44f+j*.68f,1.59f,1.1f,gunmetal);
            if(ak){
                barrel(-9.56f,13.17f,2.8f,1.31f,gunmetal);
                for(int i=0;i<3;i++)barrel(-7.71f+i*6.24f,-7.41f+i*6.24f,2.91f,1.31f,gunmetal);
                for(float s:{-1.f,1.f}){
                    box({-1.67f,1.51f*s,3.7f},{13.23f,.43f,.34f},iron,Axes::rotation(0,0,-s*.71f));
                    box({-3.35f,1.93f*s,3.31f},{9.96f,.28f,.58f},black,Axes::rotation(0,0,-s*.65f));
                }
                box({-9.57f,0,1.3f},{1.03f,3.08f,1.88f},black);
                box({-10.16f,0,1.31f},{.29f,2.21f,1.22f},iron);
                bevel(13,18,5.66f,5.65f,1.44f,black);
                bevel(17,34,5.81f,4.58f,-.4f,walnut);
                barrel(17.3f,32.67f,1.91f,2.55f,walnut);
                barrel(32,38,.91f,2.73f,black);
                for(int i=0;i<2;i++)barrel(17.f+14*i,18.3f+14*i,2.2f,2.52f,gunmetal);
                for(int i=0;i<3;i++)oval({20+i*4.22f,-1.66f,1.56f},{3.19f,1.61f,1.31f},black);
                box({12,0,4.7f},{11,2.54f,1.14f},iron,Axes::rotation(0,-.089f));
                box({13,0,5.24f},{8,1.55f,.32f},black,Axes::rotation(0,-.089f));
                for(float s:{-1.f,1.f}){
                    box({7,s*1.09f,5.83f},{1.84f,1.55f,1.15f},black);
                    box({42,s*.96f,5.87f},{1.57f,.47f,2.75f},black,Axes::rotation(0,0,-s*.19f));
                }
                box({42,0,3.78f},{2.2f,1.93f,3.17f},black);
                box({42,0,5.86f},{.63f,.27f,1.43f},black);
            }else{
                barrel(-9,12.54f,2.32f,1.11f,gunmetal);
                bevel(13.3f,35.3f,5.53f,5.05f,1.03f,gunmetal);
                barrel(11.87f,15.46f,3.2f,.71f,black);
                for(int j=0;j<12;j++) {
                    float xx=15.5f+j*1.65f;
                    oval({xx,-2.76f,1.68f},{1.11f,.46f,1.33f},black,Axes::rotation(0,.32f));
                    box({xx,0,2.9f},{.79f,5.93f,.66f},black);
                }
                ridges(23,13.2f,2.64f,.99f,3.79f);
                ridges(14,-8.15f,3.26f,1.37f,3.72f);
                box({-7.46f,0,2.14f},{2.0f,7.36f,1},gunmetal);
                for(int j=0;j<6;j++)box({-8.56f,-3.3f+j*.41f,2.2f},{.23f,.21f,.96f},black);
                // Low-profile open reflex optic, with a clear sight picture.
                bevel(-1,6,5.4f,1.51f,4.62f,black);
                for(float side:{-1.f,1.f}){
                    rod({1,side*2.64f,5.17f},{1,side*2.74f,9.41f},.79f,black);
                    box({1.5f,side*2.68f,6.16f},{4,.86f,2.24f},gunmetal);
                }
                for(int j=0;j<14;j++){
                    auto arch=[](float i){float t=Tau*i/28.f;return V{1,2.69f*std::cos(t),9.21f+1.89f*std::sin(t)};};
                    V p=arch(j),q=arch(j+1);
                    rod(p,q,.765f,black);
                    rod(p+V{-.34f,0,.03f},q+V{-.34f,0,.03f},.28f,iron);
                    rod(p+V{.58f,0,0},q+V{.58f,0,0},.76f,gunmetal);
                }
                for(float s:{-1.f,1.f}){
                    box({1.13f,s*2.81f,7.09f},{2.61f,.79f,3.62f},black);
                    box({.46f,s*3.235f,7.49f},{.77f,.16f,1.41f},iron);
                    box({-.21f,s*2.73f,6.16f},{.34f,.56f,.19f},0xaedbca);
                    for(int j=0;j<6;j++){
                        float q=16.33f+j*3.22f;
                        box({q,s*2.791f,.01f},{2.32f,.19f,.78f},black,Axes::rotation(0,.08f));
                        box({q,s*2.906f,.43f},{2.06f,.07f,.12f},iron,Axes::rotation(0,.08f));
                    }
                }
                for(int j=0;j<11;j++){
                    float a=Tau*j/11;
                    box({1.21f+1.37f*std::cos(a),-3.69f,5.51f+1.37f*std::sin(a)},
                        {.27f,.97f,.27f},iron,Axes::rotation(0,a));
                }
                tube({1.2f,-3.44f,5.51f},2.87f,1.47f,black,Axes::rotation(0,0,Tau/4));
                bolt(1.2f,-4.24f,5.51f,1.73f);
                box({-1.12f,0,4.91f},{.31f,3.4f,.81f},iron);
            }
            // Brushed edges, contrasting bands and a stamped number on the left face.
            box({2.4f,-2.785f,2.21f},{20.86f,.07f,.082f},iron);
            for(int i=0;i<3;i++)bolt(-6.15f+.66f*i,-2.96f,.18f,.39f);
            if(ak){
                for(int j:{0,1}){
                    float q=18.26f+14.37f*j;
                    bevel(q-.49f,q+.49f,6.08f,4.89f,-.37f,gunmetal);
                    bolt(q,-3.13f,-.44f,.61f);
                    box({q,-3.072f,1.23f},{.91f,.05f,.12f},bright);
                }
                for(int j=0;j<4;j++)box({28.46f+j*.71f,-2.936f,-1.01f},{.29f,.12f,2.19f},Timber|0x794429,Axes::rotation(0,-.18f));
                for(float s:{-1.f,1.f}){
                    box({25.13f,s*2.9f,1.09f},{12.16f,.074f,.173f},Timber|0x67341d);
                    box({25.14f,s*2.929f,-1.96f},{12.27f,.13f,.128f},Timber|0xc07741);
                }
                for(float x:{13.21f,14.3f,15.39f,16.48f}){
                    box({x,0,5.53f},{.34f,2.51f,.23f},black);
                }
                box({-12,0,3.49f},{5.4f,2.37f,1.14f},gunmetal);
                for(int j=0;j<4;j++)box({-13.97f+j*1.31f,0,4.04f},{.67f,2.42f,.19f},black);
            }else{
                for(int j=0;j<5;j++)box({11.62f,-2.83f,.14f+j*.3f},{2.32f,.21f,.107f},iron);
                box({-6.48f,-2.947f,-.61f},{2.58f,.15f,.22f},0xc68641);
            }
        }
        gloveMesh(c);
        root={};frame={};
        if(external&&withOperator)operatorMesh(c);
        if(c.screen!=Inspect && c.screen!=Flight)for(const auto& fx:c.events)if(fx.serial)casing(fx,c.visualTime-fx.birth);
    }
};
} // namespace Loft
#include "RangeOperator.h"
