    void islandMap(){
        triangles.clear();solids.clear();spin=129438u;frame={};root={};
        // Grid diagonals and elevations match Survey::at. Vertex colours
        // interpolate beach, dune and grass weights independently of shadows.
        constexpr int N=Survey::N;
        constexpr float step=Survey::scale;
        triangles.reserve(250000);
        auto point=[](float x,float y){
            V p{x,y,earth(x,y)};auto n=coastNormal(p);
            return SurfaceVertex{p,n,(28u<<24)|(uint32_t(cap(p.z*2-100,0,255))<<16)|0x007452};
        };
        for(int i=-N;i<N;i++)for(int j=-N;j<N;j++){
            float x=i*step,y=j*step;
            auto a=point(x,y),b=point(x+step,y),c=point(x+step,y+step),d=point(x,y+step);
            if(std::max(std::max(a.p.z,b.p.z),std::max(c.p.z,d.p.z))< -6)continue;
            triangles.insert(triangles.end(),{a,b,c,a,c,d});
        }
        // The foam band follows actual sampled depth. A wide outer belt
        // extends the ocean to the horizon even when the camera is airborne.
        auto seaPoint=[](float x,float y){
            uint32_t depth=uint32_t(cap(-earth(x,y)*.56f,0,255));
            return SurfaceVertex{{x,y,0},{0,0,1},(27u<<24)|(depth<<16)};
        };
        for(int i=-N-1;i<=N;i++)for(int j=-N-1;j<=N;j++){
            float x=i*step,y=j*step,l=i==-N-1?-49000:x,r=i==N?49000:x+step,
                  bot=j==-N-1?-49000:y,t=j==N?49000:y+step;
            if(std::min(std::min(earth(l,bot),earth(r,bot)),std::min(earth(l,t),earth(r,t)))>5)continue;
            auto a=seaPoint(l,bot),b=seaPoint(r,bot),c=seaPoint(r,t),d=seaPoint(l,t);
            triangles.insert(triangles.end(),{a,b,c,a,c,d});
        }
        int id=0;for(auto h:cottages)dwelling(h,id++,true);
        for(auto w:seawalls){
            float z=earth(w.x,w.y);
            box({w.x,w.y,z+w.h*.5f-99},{w.sx,w.sy,w.h+198},Brick|0x9c6549);
            box({w.x,w.y,z+w.h},{w.sx+9,w.sy+9,16},Stone|0xe4cfb4);
            for(float s:{-1.f,1.f}){
                V p{w.x+(w.sx>w.sy?w.sx*.5f*s:0),w.y+(w.sy>w.sx?w.sy*.5f*s:0),z};
                box(p,{74,74,w.h*2+50},Plaster|0xdcc594);
                box(p+V{0,0,w.h+31},{82,82,12},Stone|0xfbe7c4);
            }
        }
        // Tapered coastal pines and leaning palms. Crowns use the existing
        // alpha-cut leaf atlas. The long fronds use shaped midribs and leaflets.
        int j=0;
        for(auto t:landscape().trees){
            root={t.x,t.y,earth(t)};float h=t.z;bool palm=(j++%3==0||root.z<200);
            V mid{23,9,h*.44f},top{palm?76.f:30.f,17,h*.84f};
            rod({0,0,-39},mid,52,Trunk|0x715137);rod(mid,top,36,Bark|0x8d6847);
            if(palm){
                for(int k=0;k<12;k++){
                    float q=k*2.4f+j,rad=h*(.24f+.14f*rand01());
                    V d{std::cos(q),std::sin(q),0},v{-d.y,d.x,0};
                    V last=top;float curl=(k%3-1)*.41f;
                    for(int m=1;m<=5;m++){
                        float t=m*.2f;
                        V p=top+d*(rad*t)+V{0,0,rad*t*(1.01f-t*1.29f+curl)};
                        float w=rad*(.15f-.078f*t);
                        for(float side:{1.f,-1.f}){
                            V a=last+v*(w*side)+d*24-V{0,0,w*.46f};
                            V b=p+v*(w*.8f*side)+d*24-V{0,0,w*.61f};
                            V n=unitV(v*side+V{0,0,1.15f});
                            uint32_t tone=m>3?0x779543u:k%2?0x526f30u:0x396638u;
                            triangles.insert(triangles.end(),{{root+last,n,tone},{root+p,n,tone},{root+a,n,tone},
                                {root+a,n,tone},{root+p,n,tone},{root+b,n,tone}});
                        }
                        last=p;
                    }
                }
                oval(top,{226,232,175},Leaves|0x6c992e);
            }else for(int k=0;k<8;k++){
                float q=k*2.4f,rad=h*(.21f-.021f*k);
                V p=top+V{std::cos(q)*rad,std::sin(q)*rad,(k-5)*.074f*h};
                rod({26,10,p.z-61},p,14,Bark|0x755641);
                oval(p,{h*.52f,h*.45f,h*.48f},Leaves|0x476438,Axes::rotation(q));
            }
        }
        root={};
        const Garden clearings(3,solids);
        for(int n=0;n<3100;n++){
            V p={rand01()*30400-15200,rand01()*26500-13250,0};
            if(n<320)p={rand01()*6900-2500,rand01()*4900+8800,0};
            p.z=earth(p);if(p.z<99||clearings.overlaps(p,{83,83,82}))continue;
            if(n%5==0)oval(p+V{0,0,36},{182,154,144},Leaves|0x7d9b46,Axes::rotation(rand01()*Tau));
            for(int j=0;j<10;j++){
                V b=p+V{rand01()*103-50,rand01()*103-50,-6};b.z=earth(b)-4;
                V d{rand01()*9-4,rand01()*9-4,0},h{rand01()*17,2,21+rand01()*46};
                V up{.16f,.17f,.965f};
                triangles.insert(triangles.end(),{{b-d,up,0x44572c},{b+d,up,0x5a702d},{b+h,up,0xbac65a}});
            }
        }
        // The striped beacon is a navigation landmark on the eastern cape.
        root={10900,6660,earth(10900,6660)};
        for(int k=0;k<7;k++)tube({0,0,95.f+209*k},532.f-32*k,218,k%2?Plaster|0xc5402e:Plaster|0xf2e8cf);
        tube({0,0,1472},492,61,Steel|0x283d47);tube({0,0,1590},259,218,0xffcc67,{},true);
        for(int i=0;i<10;i++){
            float a=i*Tau/10;
            box({150*std::cos(a),150*std::sin(a),1617},{19,19,237},Steel|0x223d43);
        }
        for(int i=0;i<9;i++)tube({0,0,1730.f+21*i},405.f-43*i,24,Tile|0xb44432);
        root={};
        for(int k=0;k<16;k++){
            float q=Tau*k/16.f;
            V p={std::cos(q)*23700,std::sin(q)*22300,-600};
            for(int j=0;j<3;j++)oval(p+V{rand01()*900,rand01()*700,0},{2200+rand01()*3120,2400,1400+rand01()*1400},Stone|0x657464,Axes::rotation(q,.16f));
        }
        box({0,0,0},{56000,56000,56000},Sky|0x9fc3d9);
    }
