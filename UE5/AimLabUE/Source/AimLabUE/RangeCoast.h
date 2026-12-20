// Mean water level is zero. The exact same triangle is used for walking,
// surface impacts, shadow geometry and the shoreline.
inline constexpr Lot cottages[]={
    {2150,11100,1010,925,2,0xecd3a3},{4260,9090,945,1060,2,0xaed1ce},
    {-620,9190,1150,990,2,0xe69a69},{-3140,7400,917,1025,2,0xe6d8b3},
    {7440,6210,1080,990,2,0xc5d8cd},{9640,5270,955,934,2,0xdba372},
    {-8920,5750,942,912,2,0xd4956b},{-10240,3470,1030,1070,2,0xbad1c4},
    {-2910,-360,1010,869,2,0xf0d7ae},{700,-1350,976,890,2,0xd0845c},
    {3420,430,1090,1060,2,0x9ebfba},{680,2460,890,954,2,0xf5d7a3},
    {-6800,-5820,1020,910,2,0xb3c7c0},{-4810,-7090,910,1050,2,0xde986b},
    {4820,-7260,1070,840,2,0xd1ac83},{7500,-5410,1110,980,2,0xe2d7b4}
};
inline constexpr Cover seawalls[]={
    {2510,10185,1540,43,132},{3240,10500,50,639,132},{-1500,9420,46,1080,157},
    {-2170,6580,1460,48,141},{6810,5260,1260,53,140},{9850,4320,1410,50,162},
    {-7990,5690,46,1310,150},{-9370,2810,1330,54,172},
    {-2550,600,1220,53,165},{-280,-960,48,1200,143},{3370,-510,1360,52,160},
    {970,3310,1480,43,156},{-6030,-5720,51,1240,162},{-4520,-6200,1080,44,136},
    {3920,-6950,47,1370,167},{6810,-6290,1340,55,142}
};
inline constexpr V hollows[]={{380,10530,520},{-5290,6070,733},{-5460,1480,892},{5520,3940,910},
    {8410,-1210,685},{2240,-3280,746},{-8830,-3410,610},{-980,6640,520},{-1860,-4790,766}};
inline float coast(float x,float y){
    return 1-std::sqrt(x*x/(15000.f*15000)+y*y/(12400.f*12400))
        +.073f*std::sin(x*.00055f+y*.00008f)-.043f*std::sin(y*.00077f+x*.0002f);
}
inline float sCurve(float t){t=cap(t,0,1);return t*t*(3-2*t);}
inline float plain(float x,float y){
    float s=coast(x,y);
    float a=std::sin(x*.00056f+.61f)*std::sin(y*.00063f+1.3f);
    float b=std::cos(x*.0016f+y*.0009f)+std::sin(y*.00127f-x*.0008f);
    return std::min(215.f,std::max(-670.f,s*1950))+
        sCurve((s-.061f)*5.3f)*(170+115*a+38*b+260*std::exp(-((x+2910)*(x+2910)+(y-3650)*(y-3650))/6400000.f));
}
inline float islandNode(float x,float y){
    float z=plain(x,y);
    for(auto l:cottages){
        float edge=std::max(std::abs(x-l.x)-l.sx*.5f,std::abs(y-l.y)-l.sy*.5f);
        if(edge<790)z+=(plain(l.x,l.y)-z)*sCurve((790-edge)/540);
    }
    for(auto h:hollows){
        float d=((x-h.x)*(x-h.x)+(y-h.y)*(y-h.y))/(h.z*h.z);
        if(d<1)z-=std::min(207.f,h.z*.245f)*sCurve(1-d);
    }
    return z;
}
struct Survey {
    static constexpr int N=120;
    static constexpr float scale=160;
    float z[N*2+1][N*2+1];
    Survey(){for(int i=-N;i<=N;i++)for(int j=-N;j<=N;j++)z[i+N][j+N]=islandNode(i*scale,j*scale);}
    float at(float x,float y)const{
        float a=cap(x/scale+N,0,2*N-.001f),b=cap(y/scale+N,0,2*N-.001f);
        int i=int(a),j=int(b);a-=i;b-=j;
        float p=z[i][j],q=z[i+1][j],r=z[i][j+1],s=z[i+1][j+1];
        return a>b?p+(q-p)*a+(s-q)*b:p+(s-r)*a+(r-p)*b;
    }
};
inline float earth(float x,float y){static const Survey survey;return survey.at(x,y);}
inline float earth(V p){return earth(p.x,p.y);}
inline V coastNormal(V p){
    V n{earth(p.x-32,p.y)-earth(p.x+32,p.y),earth(p.x,p.y-32)-earth(p.x,p.y+32),64};
    return n*(1/std::sqrt(n.dot(n)));
}
struct Landscape {
    std::vector<V> trees;
    // Preindex the trunks once. Each cell stores neighbours touching its
    // border too, so a pedestrian only needs a single small bucket.
    static constexpr int side=40;
    std::vector<V> bins[side*side];
    static int coord(float x){return int(cap(std::floor(x*.001f)+20,0,side-1));}
    bool blocked(V p,float pad)const{
        const auto& candidates=pad>180.f?trees:bins[coord(p.x)*side+coord(p.y)];
        for(auto t:candidates)if(intersects(p,t.x,t.y,49,49,pad))return true;
        return false;
    }
    Landscape(){
        uint32_t seed=334966u;
        auto next=[&](){seed=1664525u*seed+1013904223u;return float(seed>>8)/16777216.f;};
        auto plant=[&](V p){
            if(earth(p)<86)return;
            for(auto h:cottages)if(intersects(p,h.x,h.y,h.sx,h.sy,160+p.z*.57f))return;
            for(auto h:seawalls)if(intersects(p,h.x,h.y,h.sx,h.sy,185))return;
            for(auto t:trees)if(intersects(p,t.x,t.y,560,560,0))return;
            if(intersects(p,0,12600,840,900,0)||intersects(p,10900,6660,1900,1900,0))return;
            trees.push_back(p);
            for(int x=coord(p.x-208);x<=coord(p.x+208);x++)
                for(int y=coord(p.y-208);y<=coord(p.y+208);y++)bins[x*side+y].push_back(p);
        };
        plant({-701,11950,1000});plant({961,11560,864});plant({3400,11780,958});
        for(int i=0;i<1900&&trees.size()<183;i++)plant({next()*30400-15200,next()*26800-13400,540+next()*619});
    }
};
inline const Landscape& landscape(){static const Landscape map;return map;}
inline const Lot* building(V p,bool island,float pad=0){
    if(island){for(auto& a:cottages)if(intersects(p,a.x,a.y,a.sx,a.sy,pad))return &a;}
    else for(auto& a:homes)if(intersects(p,a.x,a.y,a.sx,a.sy,pad))return &a;
    return nullptr;
}
inline bool islandOpen(V p,float pad,bool npc){
    if(std::abs(p.x)>18300-pad||std::abs(p.y)>17800-pad)return false;
    if(npc&&(earth(p)<28||building(p,true,pad+20)))return false;
    for(auto h:seawalls)if(intersects(p,h.x,h.y,h.sx,h.sy,pad+8))return false;
    if(landscape().blocked(p,pad))return false;
    return !intersects(p,10900,6660,532,532,pad);
}
inline bool accessible(V p,float pad,bool island) {
    if(island)return islandOpen(p,pad,true);
    return passable(p,pad);
}
inline V strideOutside(V p,V next,float pad,bool island){
    if(!island)return slideTown(p,next,pad);
    if(islandOpen({next.x,p.y,0},pad,true))p.x=next.x;
    if(islandOpen({p.x,next.y,0},pad,true))p.y=next.y;
    p.z=earth(p);return p;
}
struct HousePlan {
    const float a,b,run,side;
    static constexpr float storey=317;
    explicit HousePlan(Lot h):a(h.sx*.5f),b(h.sy*.5f),run(std::min(276.f,a-137)),side(b-180){}
    // The two landings are level with the two floors. The continuous ramp is
    // coincident with the centre of each tread so the camera never stair-steps.
    float stair(float x)const{return cap((x+run)/(run*2),0,1)*storey;}
    bool enter(float x,float y,float z,float oldY,float& height)const{
        if(std::abs(y)>b-43&&std::abs(x)<a+43)return false;
        if(std::abs(x)>a-43&&std::abs(x)<a+43&&std::abs(y)<b+43&&
           (std::abs(y)>63||z>100))return false;
        if(std::abs(x)>a||std::abs(y)>b){height=0;return z<60;}
        bool lane=y>side;
        if(x>-run-14&&x<run+14&&lane!=(oldY>side))return false;
        if(lane&&x>-run&&x<run){
            height=stair(x);
            if(std::abs(height-z)>25)return false;
        }else height=z>=storey*.5f?storey:0;
        if(height<1){
            if(lane && x>=run-1)return false;
            if(y< -b+149&&std::abs(x)<160)return false;
            if(y< -b+308&&y> -b+127&&std::abs(x)<115)return false;
            if(x>a-115&&y< -100)return false;
        }else{
            if(lane&&x< -run+1)return false;
            if(y< -b+212&&std::abs(x)<164)return false;
            if(x< -a+122&&y< -98)return false;
        }
        return !(y>side-29&&y<=side&&x>-run-9&&x<run+9);
    }
};
inline bool walkTo(V& p,V desired,bool island){
    const float r=34;
    if(island){if(!islandOpen(desired,r,false))return false;}
    else{
        if(desired.x<xlo+r||desired.x>xhi-r||desired.y<ylo+r||desired.y>yhi-r)return false;
        for(auto a:fences)if(intersects(desired,a.x,a.y,a.sx,a.sy,r+7))return false;
        for(auto a:groves)if(intersects(desired,a.x,a.y,45,45,r))return false;
    }
    desired.z=island?earth(desired):0;
    if(const Lot* h=building(desired,island,45)){
        float h0=island?earth(h->x,h->y):0;
        float level=p.z-h0;
        if(!HousePlan(*h).enter(desired.x-h->x,desired.y-h->y,p.z-h0,p.y-h->y,level))return false;
        desired.z=h0+level;
    }
    p=desired;return true;
}
