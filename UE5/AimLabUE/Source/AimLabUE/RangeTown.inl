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
        for(auto h:homes)dwelling(h,id++,false);
        for(auto g:groves){
            bool slim=int(g.x)%3==0||building(g,false,320);
            tree(g.x,g.y,g.z,slim);
            bush(g.x+36,g.y-46,0,146,81);
        }
        // Behind the town wall, a cypress grove and the station clock tower.
        for(int j=0;j<27;j++){
            float x=-2950.f+9600.f*rand01(),y=(j%2?1.f:-1.f)*(3000+985*rand01());
            tree(x,y,676+555*rand01(),j%4!=0);
        }
        for(float x:{-2820.f,4950.f})for(int j=0;j<8;j++){
            float y=-2600+j*731.f;
            if(x>0&&std::abs(y-476)<565)continue;
            tree(x,y,676+475*rand01(),j%2);
        }
        box({4900,476,587},{479,480,1174},Plaster|0xf2ca96);
        for(float height:{780.f,1030.f,1167.f})box({4900,476,height},{512,516,26},stone);
        hip(4900,476,1210,590,590,312,Tile|0xc9693e);
        Axes clockFace=Axes::rotation(0,Tau*.25f);
        tube({4651,476,911},186,25,iron,clockFace);
        tube({4633,476,911},161,17,0xf8dda3,clockFace);
        bar({4620,476,911},{4620,456,966},8,8,iron);
        bar({4620,476,911},{4620,515,916},10,10,iron);
        for(auto a:fences){
            float x=a.sx>a.sy?0.f:143.f,y=x?0.f:138.f;
            for(int k=-1;k<=1;k++)
                bush(a.x+x+k*y,a.y+y+k*x,0,122,62+38*rand01());
        }
        for(int i=0;i<420;i++){
            float x=xlo+(xhi-xlo)*rand01(),y=ylo+(yhi-ylo)*rand01();
            if(std::abs(y)<460||std::abs(x+289)<211||std::abs(x-888)<211||std::abs(x-2573)<211||!passable({x,y,0},69))continue;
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
