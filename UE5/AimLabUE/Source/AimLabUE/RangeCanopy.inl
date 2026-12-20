    // Physical building envelopes are also used by the vegetation pass.
    // Apply once, before baking either the visible scene or its shadow mesh.
    struct Plot {V centre,extent;};
    struct Garden {
        std::vector<Plot> plots;
        void add(float x,float y,float w,float d,float floor,float ceiling,float gap){
            plots.push_back({{x,y,(floor+ceiling)*.5f},{w*.5f+gap,d*.5f+gap,(ceiling-floor)*.5f}});
        }
        Garden(int site,const std::vector<Solid>& staticMap){
            auto house=[&](const Lot& h,float base){
                add(h.x,h.y,h.sx,h.sy,base-22,base+862,48);
                for(int s:{-1,1})add(h.x+s*h.sx*.5f,h.y,247,283,base-12,base+313,9);
            };
            if(site==3){
                for(auto h:cottages)house(h,earth(h.x,h.y));
                for(auto w:seawalls){
                    float z=earth(w.x,w.y);
                    add(w.x,w.y,w.sx,w.sy,z-199,z+w.h+43,45);
                }
                add(10900,6660,536,536,-100,2700,13);
            }else if(site==2){
                for(auto h:homes)house(h,0);
                for(auto w:fences)add(w.x,w.y,w.sx,w.sy,-5,w.h*1.06f+18,41);
                for(float x:{xlo-19,xhi+19})add(x,0,40,yhi-ylo,-4,254,47);
                for(float y:{ylo-19,yhi+19})add(1145,y,xhi-xlo,40,-4,254,47);
                add(4900,476,590,590,-9,1550,15);
            }else if(site==0){
                add(2123,-270,866,1550,-6,1080,15);add(1962,715,1160,884,-6,970,15);
                add(1424,-804,645,676,-8,390,12);
                add(-680,0,74,2225,-14,240,7);
                for(float s:{1.f,-1.f})add(330,s*1080,2424,88,-14,222,7);
                for(const auto& a:staticMap)if((a.tint>>24)==(Plaster>>24)&&a.size.x>800&&a.size.y>610&&std::abs(a.p.y)>1700)
                    add(a.p.x,a.p.y,a.size.x,a.size.y,-16,a.size.z+220,53);
            }
        }
        // Signed separation to the nearest box. A complete crown or a leaf
        // card must clear one separating plane, including its projected depth.
        float room(V p)const{
            float margin=1e8f;
            for(auto box:plots){
                V d=p-box.centre,e=box.extent;
                float clear=std::max({std::abs(d.x)-e.x,std::abs(d.y)-e.y,std::abs(d.z)-e.z});
                margin=std::min(margin,clear);
            }
            return margin;
        }
        bool overlaps(V p,V e)const{
            for(auto b:plots){
                auto d=p-b.centre,r=b.extent+e;
                if(std::abs(d.x)<r.x&&std::abs(d.y)<r.y&&std::abs(d.z)<r.z)return true;
            }
            return false;
        }
        static V limits(const Solid& s){
            auto a=s.basis.f*s.size.x,b=s.basis.r*s.size.y,c=s.basis.u*s.size.z;
            auto axis=[](float f,float r,float u){return .5f*(std::abs(f)+std::abs(r)+std::abs(u));};
            return {axis(a.x,b.x,c.x),axis(a.y,b.y,c.y),axis(a.z,b.z,c.z)};
        }
        // Spray origins stay within 0.47 of the longest axis. The farthest
        // corner of the crossed leaf cards adds at most 0.59 of that axis.
        static float crown(const Solid& s){return 1.07f*std::max({s.size.x,s.size.y,s.size.z});}
    };
    void trimGarden(int site){
        Garden garden(site,solids);
        auto blocked=[&](Solid& s){
            unsigned kind=s.tint&0xff000000u;
            if(kind==Leaves){
                float span=garden.room(s.p)-2.f,r=Garden::crown(s);
                if(span<7)return true;
                if(span<r)s.size=s.size*(span/r);
            }else if(kind==Trunk||kind==Bark){
                return garden.overlaps(s.p,Garden::limits(s));
            }
            return false;
        };
        size_t retained=0;
        for(auto& s:solids){
            if(blocked(s))continue;
            if(&s!=&solids[retained])solids[retained]=s;
            retained++;
        }
        solids.resize(retained);
    }
