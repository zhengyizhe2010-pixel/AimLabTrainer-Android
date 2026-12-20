    // World-space fracture decals. Each mark retains the seed and incidence
    // of the original contact so no edges crawl when the camera turns.
    void impressions(const Course& c,bool detailed=false){
        for(int i=0;i<c.count;i++){
            const auto& scar=c.scars[i];
            V point=scar.at;
            if(scar.target>=0){
                const Marker& mark=c.marks[scar.target];
                if(!mark.visible && (c.mode==Reflex || mark.down<.25f))continue;
                point=mark.p+scar.at;
            }
            uint32_t seed=scar.pattern;
            auto random=[&](){seed=seed*1664525u+1013904223u;return float(seed>>8)/16777216.f;};
            bool plate=scar.target>=0||scar.material==(Steel>>24);
            bool wood=scar.material==(Timber>>24)||scar.material==(Slats>>24)||scar.material==(Bark>>24)||scar.material==(Trunk>>24);
            bool brick=scar.material==(Brick>>24),glass=scar.material==(Glass>>24);
            V n=scar.normal;
            Axes axes=normalAxes(n);
            float slant=scar.tangent.dot(scar.tangent);
            V along=slant>.004f?unitV(scar.tangent):axes.f;
            if(wood)along=axes.r;
            V across=n.cross(along);
            float stretch=1+.69f*slant+(wood?.74f:0.f);
            float rad=scar.width*(plate?.43f:.46f);
            V o=point+n*(.88f+float(i%7)*.063f);
            if(detailed){
                // On GLES pack local UV and a stable pattern index into the colour
                // channels. The fragment program resolves grit at display scale.
                uint32_t kind=plate?22:wood?23:brick?24:glass?25:26;
                uint32_t key=(kind<<24)|((seed>>11)&255u);
                V x=along*(rad*stretch*2.15f),y=across*(rad*2.15f);
                SurfaceVertex A{o-x-y,n,key},B{o+x-y,n,key|0xff0000u};
                SurfaceVertex C{o+x+y,n,key|0xffff00u},D{o-x+y,n,key|0xff00u};
                triangles.insert(triangles.end(),{A,B,C,A,C,D});
                // Give rough surfaces an actual raised, broken lip with
                // depth-tested facets, alongside the material-specific decal.
                if(!plate&&!glass && (point-c.pos).dot(point-c.pos)<(c.scoped()?3600.f*3600:1550.f*1550)){
                    for(int j=0;j<11;j++){
                        float a=Tau*(j+.24f*random())/11;
                        V d=along*(std::cos(a)*stretch)+across*std::sin(a);
                        V t=unitV(n.cross(d));
                        V q=o+d*(rad*(.61f+.29f*random()));
                        float w=rad*(.05f+.16f*random());
                        uint32_t tone=wood?0xa16c40:brick?0xad6843:0xa89c83;
                        SurfaceVertex left{q-t*w,n,tone},right{q+t*w,n,tone},
                          ridge{q+n*w*.85f,unitV(n-d),tone},tip{q+d*w*1.9f,unitV(n+d),tone};
                        triangles.insert(triangles.end(),{left,right,ridge,left,ridge,tip,ridge,right,tip});
                    }
                }
                continue;
            }
            uint32_t dust=plate?0xe2d3a8:wood?0xb88453:brick?0xc68462:glass?0xe7f4f5:0xb9afa0;
            uint32_t cut=plate?0x675447:wood?0x482817:brick?0x713f30:glass?0x809dad:0x695e57;
            uint32_t deep=Ash|0x181418;
            auto face=[&](V a,V b,V d,uint32_t col,V light){
                triangles.insert(triangles.end(),{{a,light,col},{b,light,col},{d,light,col}});
            };
            const int N=17;
            V ray[N],pit[N],rim[N],chips[N];
            float phase=Tau*random();
            for(int k=0;k<N;k++){
                float a=phase+Tau*(k+(random()-.5f)*.49f)/N;
                ray[k]=along*(std::cos(a)*stretch)+across*std::sin(a);
                float tooth=.64f+random()*.49f;
                pit[k]=o+ray[k]*(rad*tooth*(.48f+.32f*random()))+n*.04f;
                rim[k]=o+ray[k]*(rad*tooth*1.08f)+n*(.18f+.19f*random());
                chips[k]=o+ray[k]*(rad*(tooth+.13f+random()*.53f)) - n*.21f;
            }
            for(int k=0;k<N;k++){
                int j=(k+1)%N;
                V slope=unitV(n-ray[k]*.86f);
                uint32_t flank=k%4==0?deep:cut;
                uint32_t highlight=ray[k].z<-.28f||random()<.29f?dust:cut;
                face(o,pit[k],pit[j],deep,n);
                face(pit[k],rim[k],rim[j],flank,slope);
                face(pit[k],rim[j],pit[j],flank,slope);
                face(rim[k],chips[k],rim[j],highlight,n);
                if(k%3)face(rim[j],chips[k],chips[j],random()<.4f?cut:dust,n);
            }
            int cracks=glass?9:plate?3:wood?5:6;
            for(int k=0;k<cracks;k++){
                int j=int(random()*N);
                V dir=wood?along*(k%2?1.f:-1.f)+across*((random()-.5f)*.9f):ray[j];
                V side=unitV(n.cross(dir));
                V start=rim[j]-n*.21f;
                V elbow=start+dir*(rad*(.16f+.48f*random()))+side*(rad*(random()-.5f)*.62f);
                V end=elbow+dir*(rad*(.22f+random()*(glass?2.8f:wood?1.5f:plate?.22f:.83f)));
                V thin=side*(rad*(plate?.087f:.057f));
                face(start-thin*2,start+thin*2,elbow-thin,cut,n);
                face(start+thin*2,elbow+thin,elbow-thin,cut,n);
                face(elbow+thin,elbow-thin,end,glass?dust:deep,n);
                if(!plate&&k%2)face(elbow,elbow+thin,elbow+dir*rad*.38f+side*rad*.49f,cut,n);
                V chip=end+side*(rad*.28f);
                face(chip,chip+thin*2,chip+dir*(rad*(.13f+.16f*random())),dust,n);
            }
        }
    }
