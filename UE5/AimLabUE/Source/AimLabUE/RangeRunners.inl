    // Joint positions also drive the picking volumes. Tapered rings keep
    // all 24 silhouettes smooth without duplicating the inspection mesh.
    void runner(const Runner& r,int id,V camera,V forward,bool fast,float scale=1){
        RunRig m(r);
        V diff=m.chest-camera;
        float distance2=diff.dot(diff)*scale*scale;
        if(diff.dot(forward)<-120)return;
        const bool near=distance2<(fast?1360*1360:1880*1880),close=distance2<(fast?864*864:1150*1150);
        constexpr uint32_t uniforms[]={0xa56646,0x6c869b,0x957d54,0xab4c39,0x536c60,0x706487};
        const uint32_t coat=Fabric|uniforms[id%6],vest=Fabric|0x353e45,boot=Leather|0x24232b,
            pants=Fabric|(id%2?0x474453:0x354451),dark=Rubber|0x1e242d,visor=Visor|0xe79b46;
        const uint32_t color=r.struck>.11f?0xffe3ac:0xff7b34;
        // At sub-pixel limb widths keep joint motion but omit seams and
        // circular cross sections. Zoom brings the full mesh back.
        patrolKit(m,id,near,close,distance2>5200.f*5200.f);
        if(distance2>5200.f*5200.f){
            box(m.helmet,{25,27,29},coat,m.body);
            box(m.chest-m.body.u*9,{34,43,53},vest,m.body);
            box(m.waist,{29,35,21},pants,m.body);
            for(int i=3;i<11;i++){
                const auto& limb=m.parts[i];
                bar(limb.a,limb.b,limb.radius*2,limb.radius*2,limb.part==LegZone?pants:coat);
            }
            return;
        }
        // Use the same joint transforms as collision picking. Four asymmetric
        // cuts shape the long bones; short straps keep a crisp edge.
        auto sleeve=[&](V a,V b,float x,float y,float end,uint32_t tint){
            V d=b-a,axis=unitV(d);
            V vx=unitV(axis.cross(std::abs(axis.z)<.78f?V{0,0,1}:m.axes.f));
            V vy=axis.cross(vx);
            int segments=close?10:near?8:fast?5:6;
            bool sculpt=near && d.dot(d)>144;
            int cuts=sculpt?4:1;
            V p[10],q[10],n[10],spoke[10];
            for(int j=0;j<segments;j++){
                float rad=Tau*j/segments;
                auto shape=[](float t){return t*(1.46f-.46f*std::abs(t));};
                float u=std::cos(rad),v=std::sin(rad);
                n[j]=unitV(vx*(u*(.44f+.56f*u*u))+vy*(v*(.44f+.56f*v*v)));
                spoke[j]=vx*(x*shape(u))+vy*(y*shape(v));
            }
            constexpr float level[]={0,.16f,.41f,.78f,1};
            constexpr float scale[]={.89f,1.019f,1.065f,.967f,.84f};
            for(int k=0;k<=cuts;k++){
                float s=sculpt?level[k]:float(k);
                float t=(1+(end-1)*s)*(sculpt?scale[k]:1);
                V center=a+d*s+axis*(4.24f*s-2.12f)+vy*(sculpt&&k==2?.083f*y:0);
                for(int j=0;j<segments;j++)q[j]=center+spoke[j]*t;
                for(int j=0;j<segments;j++){
                    int l=(j+1)%segments;
                    if(k)triangles.insert(triangles.end(),{
                        {p[j],n[j],tint},{q[j],n[j],tint},{q[l],n[l],tint},
                        {p[j],n[j],tint},{q[l],n[l],tint},{p[l],n[l],tint}});
                    if(!k||k==cuts){
                        V up=axis*(k?1.f:-1.f);
                        triangles.insert(triangles.end(),{{q[j],up,tint},{q[l],up,tint},{center+up*.85f,up,tint}});
                    }
                }
                for(int j=0;j<segments;j++)p[j]=q[j];
            }
        };
        auto U=m.body.u,F=m.body.f,R=m.body.r;
        sleeve(m.waist-U*6,m.chest+U*8,17,15,1.21f,coat);
        sleeve(m.waist-U*3,m.waist+U*8,17.8f,16.7f,1,dark);
        sleeve(m.chest-U*19,m.chest+U*6,22,17.8f,1,vest);
        sleeve(m.chest+U*6,m.chest+U*18,20,15,.56f,coat);
        Axes gaze=m.axes.local(Axes::rotation(.46f*r.scan,-.045f-.11f*r.landing-.18f*r.struck+r.aimPitch*r.raised*.52f,.037f*r.turn-.088f*r.raised));
        V H=gaze.f,S=gaze.r,T=gaze.u;
        sleeve(m.chest+U*9,m.helmet-T*5,9,9,1.08f,dark);
        sleeve(m.helmet-T*10,m.helmet+T*9,10.6f,11.6f,1.12f,boot);
        sleeve(m.helmet+T*4,m.helmet+T*11,13.42f,14.26f,.94f,coat);
        sleeve(m.helmet+T*11,m.helmet+T*15-H,12.38f,13.57f,.63f,coat);
        // Wrap the shield around the cheeks. The normals follow the curve
        // rather than stretching a flat reflection across the face.
        if(near){
            auto shield=[&](float a,float v){
                float cs=std::cos(a),sn=std::sin(a);
                V pt=m.helmet+H*(1.4f+cs*(13.31f-.6f*v*v))+S*(12.69f*sn)+T*(1.1f+v*3.47f-.49f*sn*sn);
                return SurfaceVertex{pt,unitV(H*cs+S*sn+T*(v*.21f)),visor};
            };
            const int count=close?12:6;
            for(int n=0;n<count;n++){
                float a=-1.28f+2.56f*n/count,b=a+2.56f/count;
                for(int j=-1;j<1;j++){
                    auto v0=shield(a,j),v1=shield(b,j),v2=shield(b,j+1),v3=shield(a,j+1);
                    triangles.insert(triangles.end(),{v0,v1,v2,v0,v2,v3});
                }
                for(float t:{-1.f,1.f})bar(shield(a,t).p,shield(b,t).p,1.23f,1.37f,dark);
            }
        }else box(m.helmet+H*11+T,{6.4f,18.9f,7.48f},visor,gaze);
        box(m.helmet+H*12+T*6,{7.25f,23.2f,1.74f},dark,gaze);
        if(near){
            for(float s:{-1.f,1.f}){
                auto q=m.chest+R*(s*18)+U*6;
                sleeve(q-U*5,q+U*7,9,8,.79f,coat);
                bar(q+R*(s*7)+U*3-F*6,q+R*(s*7)+U*3+F*6,1.4f,2.6f,color);
                V tab=m.helmet-H*3+S*(s*13);
                box(tab,{9,4,10},dark,gaze);
                bar(tab+T*4,tab-H*9+T*6,2,2,vest);
                for(int j=0;j<3;j++)bar(m.chest+F*18+R*(s*4)+U*(j*2.8f-7),
                    m.chest+F*17+R*(s*13)+U*(j*2.8f-7),1,1.8f,pants);
            }
        }
        if(close){
            // Reinforced collar, waist webbing and a hem between the vest and belt.
            sleeve(m.waist+U*8,m.waist+U*14,18,16.4f,.98f,pants);
            sleeve(m.chest+U*13,m.chest+U*16,13.53f,11.38f,.94f,vest);
            sleeve(m.helmet+T*4,m.helmet+T*5,13.32f,14.61f,1,dark);
            box(m.helmet-H*1.3f+T*15,{18.54f,9.87f,2.63f},vest,gaze);
            box(m.helmet-H*2.7f+T*16.6f,{11.46f,3.3f,.9f},pants,gaze);
            for(float s:{-1.f,1.f}){
                V cheek=m.helmet+S*(s*9.23f);
                V ear=m.helmet+S*(s*14.8f)-H*.5f;
                tube(ear,9.96f,2.18f,vest,normalAxes(S*s));
                tube(ear+S*(s*1.32f),7.82f,1.59f,pants,normalAxes(S*s));
                bar(ear+T*3+S*(s*1.5f),ear+T*8+H+S*(s*.39f),1.83f,1.33f,boot);
                bar(ear+T*7-H*5,ear+T*8+H*5,2.54f,.96f,boot);
                for(int j=0;j<3;j++)box(ear+T*10+H*(j*2.85f-3.8f)-S*(s*2.2f),{1.7f,1.69f,2.8f},vest,gaze);
                V belt=m.waist+R*(s*17.41f)+U*4;
                box(belt,{14,7.9f,10.7f},vest,m.body);
                box(belt+U*3+R*s,{15,8.4f,3.6f},pants,m.body);
                box(belt+R*(s*4.18f),{2.96f,3.41f,10.48f},dark,m.body);
                bar(m.waist+R*(s*16)+U*14+F*9,m.chest+R*(s*19)-U*6+F*8,3.64f,2.4f,vest);
                bar(cheek+H*12-T*3,cheek+S*(s*3)-T*7,2.37f,3.5f,boot);
                bar(m.helmet+T*14+S*(s*5)-H*9,m.helmet+T*16+S*(s*5)+H*5,2.18f,1.82f,vest);
                box(m.chest+F*17+R*(s*6)+U*6,{2.5f,10,1.76f},coat,m.body);
                box(m.chest+F*20+R*(s*8)-U*10,{4,7.9f,2.6f},boot,m.body);
            }
            box(m.helmet+H*14.18f-T*2.1f,{2.25f,4.2f,2.6f},dark,gaze);
            for(float s:{-1.f,1.f}){
                V cheek=m.helmet+S*(s*7.36f)-T*4.26f;
                bar(cheek+H*11,cheek+H*5+S*(s*2.8f)-T*3.8f,3.1f,3.68f,vest);
                bar(cheek+H*9-T*2,cheek-H*3+S*(s*3.2f)-T*1.9f,1.75f,1.5f,pants);
                V plate=m.chest+F*18.8f+R*(s*10.63f)-U*10.7f;
                box(plate,{7.6f,9.75f,13.62f},vest,m.body);
                box(plate+F*1.15f+U*3,{7.72f,10.2f,5.41f},pants,m.body);
                box(plate+F*5.1f,{1.14f,2.8f,7.4f},dark,m.body);
                box(plate+F*5.8f+U,{.6f,3.48f,2.31f},Steel|0x818791,m.body);
                bar(m.chest-F*25+R*(s*7),m.chest-F*25-U*5,1.94f,2.2f,color);
            }
            box(m.waist+F*16+U*2,{4,11,6},vest,m.body);
            box(m.waist+F*18+U*2,{1.3f,8,4},boot,m.body);
        }
        if(near){
            sleeve(m.chest-F*13-U*15,m.chest-F*13+U*9,12,12,.91f,vest);
            box(m.chest-F*18-U*3,{10,22,27},vest,m.body);
            for(int k=0;k<3;k++)box(m.chest-F*23+U*(2-k*5.f),{1.3f,21,2.6f},pants,m.body);
            for(float s:{1.f,-1.f}){
                bar(m.chest+R*(s*12)-F*18+U*7,m.chest+R*(s*14)+U*15,4,3.9f,dark);
                bar(m.chest+R*(s*14)+U*15,m.chest+R*(s*11)+F*17-U*4,4,4.3f,dark);
                box(m.chest-F*23+R*(s*8)-U*2,{2,3,24},dark,m.body);
                bar(m.helmet+S*(s*11)+H*8+T,m.helmet+S*(s*14)-H*5-T*2,2.2f,2.3f,dark);
                box(m.helmet+S*(s*12)-H*2+T*10,{8,2.2f,3},vest,gaze);
            }
            box(m.helmet-H*14.f+T*7,{3,13,5},dark,gaze);
            box(m.helmet-H*16.f+T*7,{1,7,1.8f},color,gaze,true);
            // Curved lower mask, gasket, and a recessed grille below the shield.
            V jaw=m.helmet+H*10.96f-T*5.7f;
            oval(jaw,{8.35f,16.1f,10.23f},vest,gaze);
            oval(jaw+H*3.38f,{2.25f,8.44f,6.17f},dark,gaze);
            for(int j=-1;j<=1;j++)
                bar(jaw+H*4.38f+T*(1.46f*j)-S*2.76f,jaw+H*4.38f+T*(1.46f*j)+S*2.76f,.48f,.59f,pants);
            for(float s:{-1.f,1.f}){
                bar(jaw+H*2+S*(s*4.94f)-T*1.7f,m.helmet+S*(s*12)+H*4-T*3,1.43f,1.55f,boot);
                bar(m.helmet+S*(s*11.84f)+T*11,m.helmet+S*(s*5.15f)+T*15-H,1.53f,1.47f,vest);
                bar(m.helmet-H*9+S*(s*8.81f)+T*10,m.helmet-H*14+S*(s*4)+T*6,1.5f,1.1f,pants);
            }
            for(int k=-1;k<=1;k++)box(m.helmet+H*15+S*(k*3.f)-T*4,{1,1,4},dark,gaze);
        }else box(m.chest-F*14-U*3,{13,31,34},vest,m.body);
        for(float s:{-1.f,1.f}){
            box(m.chest+F*(s*19),{3,24,5},color,m.body,true);
            if(near){
                box(m.chest+F*(s*18)+U*6,{4,18,4},dark,m.body);
                box(m.helmet+S*(s*12),{9,5,13},dark,gaze);
                for(int k=-1;k<=1;k++)box(m.chest+F*(s*18)+R*(k*9.f)-U*11,{6,8,12},pants,m.body);
            }
        }
        for(int i=0;i<2;i++){
            auto l=&m.parts[3+i*4];
            sleeve(l[0].a,l[0].b,10,10,.83f,coat);
            sleeve(l[1].a,l[1].b,8,8,.71f,coat);
            sleeve(l[2].a,l[2].b,11.3f,11.3f,.81f,pants);
            sleeve(l[3].a,l[3].b,8.95f,9.2f,.71f,pants);
            float raising=cap((m.foot[i].z-r.p.z-r.z-8)/23,0,1);
            Axes shoe=m.axes.local(Axes::rotation(i?.062f:-.062f,-.57f*raising));
            V toe=m.foot[i]+shoe.f*5;
            box(toe,{23,12.45f,12.48f},boot,shoe);
            glove(m,i,close);
            V upper=unitV(l[0].b-l[0].a);
            sleeve(l[0].a+upper*8,l[0].a+upper*10,10.5f,10.5f,1,color);
            if(near){
                if(close){
                    V axis=unitV(l[3].a-l[3].b);
                    V flank=unitV(axis.cross(m.axes.f));
                    Axes guard={flank.cross(axis),flank,axis};
                    V padPoint=l[3].a+guard.f*6.11f;
                    oval(padPoint,{10.9f,16.79f,19.28f},dark,guard);
                    oval(padPoint+guard.f*3.33f,{5.16f,13.11f,15.84f},vest,guard);
                }else box(l[3].a+m.axes.f*6,{9,14,16},dark,m.axes);
                box(toe-shoe.u*5,{25.2f,13.4f,4.4f},dark,shoe);
                if(close){
                    sleeve(l[0].a-upper*7,l[0].a+upper*4,8.16f,8.82f,1.19f,coat);
                    sleeve(l[0].a+upper*3,l[0].a+upper*6,11,10.4f,.94f,vest);
                    V palm=unitV(l[1].b-l[1].a);V side=m.body.r*(i?1.f:-1.f);
                    V capMid=l[0].a+side*8+upper*2.25f;
                    V plate=unitV(side-upper*side.dot(upper));
                    Axes pad={plate.cross(upper),plate,upper};
                    oval(capMid-plate*1.3f,{17,9.71f,16.36f},vest,pad);
                    oval(capMid+plate*1.85f,{12.41f,4.2f,11.91f},pants,pad);
                    for(float f:{-1.f,1.f})bar(capMid+plate*3.67f+pad.f*(f*3.8f),capMid+plate*3.67f+upper*3,1.12f,1.09f,color);
                    V elbow=l[0].b;
                    sleeve(elbow-upper*7,elbow-upper*4,8.76f,8.96f,1,vest);
                    sleeve(elbow+palm*4,elbow+palm*8,8.6f,8.41f,1,pants);
                    sleeve(elbow+palm*10,elbow+palm*11,8.46f,8.61f,1,vest);
                    V knee=l[3].a,shin=unitV(l[3].b-knee);
                    sleeve(knee+shin*9,knee+shin*11,9.51f,9.73f,1,dark);
                    sleeve(knee+shin*24,knee+shin*25,8.91f,8.99f,.97f,vest);
                    sleeve(m.hand[i]-palm*11,m.hand[i]-palm*7,7.8f,7.9f,1,vest);
                    sleeve(m.hand[i]-palm*6,m.hand[i],5.75f,5.42f,.85f,boot);
                    sleeve(l[3].a+m.axes.f*9-U*6,l[3].a+m.axes.f*9+U*6,6.8f,4.1f,1.03f,vest);
                    for(float h:{-1.f,1.f})bar(l[3].a+m.axes.f*13+U*(h*2.6f)-side*4,l[3].a+m.axes.f*13+U*(h*2.6f)+side*4,1.21f,1.25f,boot);
                    sleeve(l[0].b-upper*5,l[0].b+upper*4,8.35f,8.83f,.86f,coat);
                    V thigh=l[2].a*.54f+l[2].b*.46f;
                    box(thigh+side*9,{13,6,19},dark,m.axes);
                    box(thigh+side*12+U*5,{13,4,5},vest,m.axes);
                    sleeve(toe+shoe.f*6-shoe.u*2,toe+shoe.f*10-shoe.u*2,6.18f,3.3f,.87f,boot);
                    for(int k=0;k<3;k++)box(toe+shoe.f*(k*2.2f)+shoe.u*5.73f,{1.13f,9,1.33f},vest,shoe);
                    sleeve(l[3].b,l[3].b+unitV(l[3].a-l[3].b)*11,8.5f,8.7f,1,boot);
                    box(m.chest+R*(i?19.f:-19.f)-U*14,{12,6,15},dark,m.body);
                }
            }
        }
    }
