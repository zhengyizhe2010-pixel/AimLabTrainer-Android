    void town(){
        triangles.clear();solids.clear();spin=7281739u;frame={};root={};
        constexpr uint32_t stone=Stone|0xe1c394,iron=Steel|0x3c433e;
        box({0,0,-38},{39000,39000,70},Lawn|0x83905a);
        // Setts, a pale limestone kerb and two crossing footpaths.
        box({1145,0,-8},{6760,872,16},Paving|0xbcb7a8);
        for(float x:{-289.f,888.f,2573.f}){
            for(float sign:{1.f,-1.f}){
                float y=sign*1590;
                box({x,y,-8},{396,2307,16},Paving|0xae9c81);
                for(float edge:{-1.f,1.f})
                    box({x+edge*203,y,-3},{11,2306,8},stone);
            }
        }
        for(float s:{-1.f,1.f}){
            box({1145,s*425,-3},{6740,15,9},stone);
            for(int i=0;i<17;++i)box({-2000+391.f*i,s*347,.1f},{136,5,.62f},0xdace9f);
        }
        auto partition=[&](Cover a){
            box({a.x,a.y,a.h*.5f},{a.sx,a.sy,a.h},Brick|0xb58b69);
            box({a.x,a.y,a.h-24},{a.sx+5,a.sy+5,43},Plaster|0xdebb8d);
            box({a.x,a.y,a.h+3},{a.sx+10,a.sy+10,9},stone);
            int n=1+int(std::max(a.sx,a.sy)/330);
            for(int i=0;i<=n;i++){
                float t=float(i)/n-.5f;
                V q={a.x+(a.sx>a.sy?t*a.sx:0),a.y+(a.sx<a.sy?t*a.sy:0),0};
                box(q+V{0,0,a.h*.53f},{56,56,a.h*1.06f},Plaster|0xcba980);
                box(q+V{0,0,a.h*1.06f},{66,66,12},stone);
            }
        };
        for(auto a:fences)partition(a);
        for(float x:{xlo-19,xhi+19})partition({x,0,40,yhi-ylo,218});
        for(float y:{ylo-19,yhi+19})partition({1145,y,xhi-xlo,40,218});
        int id=0;
        for(auto h:homes){
            root={h.x,h.y,0};frame={};
            float z=h.floors*317.f;
            box({0,0,152},{h.sx,h.sy,308},Brick|0xb67859);
            if(h.floors>1)box({0,0,470},{h.sx,h.sy,328},Plaster|h.tone);
            box({0,0,298},{h.sx+22,h.sy+22,21},stone);
            box({0,0,31},{h.sx+11,h.sy+11,62},Stone|0x967c61);
            hip(0,0,z+29,h.sy+72,h.sx+72,153+(id%3)*19,Tile|(id%3?0xb75b32:0x934732));
            box({h.sx*.32f,h.sy*.23f,z+105},{68,64,245},Brick|0xb37354);
            box({h.sx*.32f,h.sy*.23f,z+231},{84,80,14},stone);
            for(int face=0;face<4;face++){
                frame=Axes::rotation(face*Tau*.25f);
                float x=-(face%2?h.sy:h.sx)*.5f,w=(face%2?h.sx:h.sy);
                for(float s:{1.f,-1.f}){
                    window(x,w*s*.29f,157,92,126,false);
                    if(h.floors==2)window(x,w*s*.28f,462,111,153,true,false);
                }
                if(face==0||face==((h.y>0)?1:3)){
                    box({x-5,0,120},{12,151,246},stone);
                    box({x-12,0,113},{11,129,232},Timber|(id%2?0x37574b:0x4e5a6a));
                    for(int k=-1;k<=1;k++)box({x-19,k*38.f,116},{4,31,192},Timber|0x645c46);
                    tube({x-25,42,112},10,12,0xfbc27f,Axes::rotation(0,Tau*.25f));
                    for(int k=-5;k<=5;k++)box({x-53,k*18.f,251},{123,18.1f,6},
                        k%2?0xffe3ad:(id%2?0x4b8783:0xbd5c44),Axes::rotation(0,.24f));
                    box({x-112,0,227},{6,199,21},id%2?0x325d58:0xa94636);
                    for(float s:{-1.f,1.f})bar({x-5,s*87,196},{x-90,s*87,237},5,5,iron);
                    box({x-18,-103,172},{15,43,48},iron);
                    digit({x-28,-103,172},29,id+1,0xffcc88,true);
                }
                if(h.floors==2){
                    box({x-14,0,393},{45,w*.60f,12},stone);
                    rod({x-42,-w*.3f,463},{x-42,w*.3f,463},5,iron);
                    for(int k=-7;k<=7;k++)box({x-42,w*.042f*k,427},{3,4,68},iron);
                }
            }
            ++id;frame={};root={};
        }
        for(auto g:groves){
            tree(g.x,g.y,g.z,int(g.x)%3==0);
            bush(g.x+36,g.y-46,0,146,81);
        }
        // Behind the town wall, a cypress grove and the station clock tower.
        for(int j=0;j<27;j++){
            float x=-2950.f+9600.f*rand01(),y=(j%2?1.f:-1.f)*(3000+985*rand01());
            tree(x,y,676+555*rand01(),j%4!=0);
        }
        for(float x:{-2820.f,4950.f})for(int j=0;j<8;j++)tree(x,-2600+j*731.f,676+475*rand01(),j%2);
        box({4900,476,587},{479,480,1174},Plaster|0xf2ca96);
        for(float height:{780.f,1030.f,1167.f})box({4900,476,height},{512,516,26},stone);
        hip(4900,476,1210,590,590,312,Tile|0xc9693e);
        Axes clockFace=Axes::rotation(0,Tau*.25f);
        tube({4651,476,911},186,25,iron,clockFace);
        tube({4633,476,911},161,17,0xf8dda3,clockFace);
        bar({4620,476,911},{4620,456,966},8,8,iron);
        bar({4620,476,911},{4620,515,916},10,10,iron);
        for(auto a:fences){
            float x=a.sx>a.sy?0.f:74.f,y=x?0.f:69.f;
            for(int k=-1;k<=1;k++)
                bush(a.x+x+k*y*2,a.y+y+k*x*2,0,162,62+38*rand01());
        }
        for(int i=0;i<420;i++){
            float x=xlo+(xhi-xlo)*rand01(),y=ylo+(yhi-ylo)*rand01();
            if(std::abs(y)<460||std::abs(x+289)<211||std::abs(x-888)<211||std::abs(x-2573)<211||!passable({x,y,0},0))continue;
            float r=28+43*rand01();
            oval({x,y,11},{r*1.8f,r,r*.84f},Leaves|0x7a8e44,Axes::rotation(rand01()*Tau,.44f));
            for(int blade=0;blade<7;blade++){
                V a={x+r*(rand01()-.5f),y+r*(rand01()-.5f),-3};
                float len=16+32*rand01();
                V b=a+V{2.8f,-2,0},c=a+V{3+rand01()*13,rand01()*4,len},n={-.12f,.36f,.92f};
                uint32_t clr=blade%2?0x728248:0x879454;
                triangles.push_back({a,n,0x43512d});triangles.push_back({b,n,clr});triangles.push_back({c,n,0xb3bc74});
            }
        }
        for(float x:{1537.f,3285.f}){
            V prev={x,-1100,579};
            for(int k=1;k<=25;++k){
                float t=k/25.f;
                V point={x,-1100+2150*t,579-92*std::sin(t*Tau*.5f)};
                bar(prev,point,2,2,iron);
                uint32_t flags[]={0xe98554,0xf7dba3,0x46888b};
                V mid=(point+prev)*.5f;auto clr=flags[k%3];V n={-1,0,0};
                triangles.push_back({prev,n,clr});triangles.push_back({point,n,clr});triangles.push_back({mid+V{7,0,-64},n,clr});
                prev=point;
            }
            for(float y:{-1100.f,1050.f})box({x,y,291},{13,13,582},iron);
        }
        box({0,0,0},{16500,16500,16500},Sky|0x9fc3d9);
    }
