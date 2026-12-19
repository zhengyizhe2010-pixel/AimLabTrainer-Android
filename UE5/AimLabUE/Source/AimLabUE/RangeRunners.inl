    // Joint positions also drive the picking volumes. Tapered rings keep
    // all 24 silhouettes smooth without duplicating the inspection mesh.
    void runner(const Runner& r,int id,V camera,V forward,bool spectate){
        RunRig m(r);
        V diff=m.chest-camera;
        float distance2=diff.dot(diff);
        if(diff.dot(forward)<-120 && !spectate)return;
        const bool near=distance2<1880*1880,close=distance2<1150*1150;
        constexpr uint32_t uniforms[]={0xbd7852,0x789aaa,0xbb995c,0xb2513c,0x668278,0x8373a0};
        const uint32_t coat=Fabric|uniforms[id%6],vest=Fabric|0x353e45,boot=Leather|0x24232b,
            pants=Fabric|(id%2?0x474453:0x354451),dark=Rubber|0x1e242d,visor=Visor|0xe79b46;
        const uint32_t color=r.struck>.11f?0xffe3ac:0xff7b34;
        auto sleeve=[&](V a,V b,float x,float y,float end,uint32_t tint){
            V axis=unitV(b-a);
            V vx=unitV(axis.cross(std::abs(axis.z)<.95f?V{0,0,1}:m.axes.r));
            V vy=axis.cross(vx);
            int segments=near?9:6;
            V p[10],q[10],n[10];
            for(int j=0;j<=segments;j++){
                float rad=Tau*j/segments;
                n[j]=vx*std::cos(rad)+vy*std::sin(rad);
                V side=vx*(x*std::cos(rad))+vy*(y*std::sin(rad));
                p[j]=a+side-axis*2.2f;q[j]=b+side*end+axis*2.1f;
                if(j){
                    triangles.insert(triangles.end(),{
                       {p[j-1],n[j-1],tint},{q[j-1],n[j-1],tint},{q[j],n[j],tint},
                       {p[j-1],n[j-1],tint},{q[j],n[j],tint},{p[j],n[j],tint},
                       {p[j-1],axis*-1,tint},{p[j],axis*-1,tint},{a-axis*3,axis*-1,tint},
                       {q[j-1],axis,tint},{q[j],axis,tint},{b+axis*3,axis,tint}});
                }
            }
        };
        auto U=m.body.u,F=m.body.f,R=m.body.r;
        sleeve(m.waist-U*6,m.chest+U*8,17,15,1.21f,coat);
        sleeve(m.waist-U*3,m.waist+U*8,17.8f,16.7f,1,dark);
        sleeve(m.chest-U*19,m.chest+U*6,22,17.8f,1,vest);
        sleeve(m.chest+U*6,m.chest+U*18,20,15,.56f,coat);
        sleeve(m.helmet-U*10,m.helmet+U*9,12,12,1.11f,boot);
        sleeve(m.helmet+U*4,m.helmet+U*11,15,14,.92f,coat);
        sleeve(m.helmet+U*11,m.helmet+U*16,13,12,.61f,coat);
        box(m.helmet+F*10+U,{9,22,8},visor,m.body);
        box(m.helmet+F*12+U*6,{8,25,2.2f},dark,m.body);
        if(near){
            sleeve(m.chest-F*13-U*15,m.chest-F*13+U*9,12,12,.91f,vest);
            box(m.chest-F*18-U*3,{10,22,27},vest,m.body);
            for(int k=0;k<3;k++)box(m.chest-F*23+U*(2-k*5.f),{1.3f,21,2.6f},pants,m.body);
            for(float s:{1.f,-1.f}){
                bar(m.chest+R*(s*12)-F*18+U*7,m.chest+R*(s*14)+U*15,4,3.9f,dark);
                bar(m.chest+R*(s*14)+U*15,m.chest+R*(s*11)+F*17-U*4,4,4.3f,dark);
                box(m.chest-F*23+R*(s*8)-U*2,{2,3,24},dark,m.body);
                bar(m.helmet+R*(s*11)+F*8+U,m.helmet+R*(s*14)-F*5-U*2,2.2f,2.3f,dark);
                box(m.helmet+R*(s*12)-F*2+U*10,{8,2.2f,3},vest,m.body);
            }
            box(m.helmet-F*14.f+U*7,{3,13,5},dark,m.body);
            box(m.helmet-F*16.f+U*7,{1,7,1.8f},color,m.body,true);
            box(m.helmet+F*13-U*5,{4,11,6},vest,m.body);
            for(int k=-1;k<=1;k++)box(m.helmet+F*15+R*(k*3.f)-U*4,{1,1,4},dark,m.body);
        }else box(m.chest-F*14-U*3,{13,31,34},vest,m.body);
        for(float s:{-1.f,1.f}){
            box(m.chest+F*(s*19),{3,24,5},color,m.body,true);
            if(near){
                box(m.chest+F*(s*18)+U*6,{4,18,4},dark,m.body);
                box(m.helmet+R*(s*12),{9,5,13},dark,m.body);
                for(int k=-1;k<=1;k++)box(m.chest+F*(s*18)+R*(k*9.f)-U*11,{6,8,12},pants,m.body);
            }
        }
        for(int i=0;i<2;i++){
            auto l=&m.parts[3+i*4];
            sleeve(l[0].a,l[0].b,10,10,.83f,coat);
            sleeve(l[1].a,l[1].b,8,8,.71f,coat);
            sleeve(l[2].a,l[2].b,11.3f,11.3f,.81f,pants);
            sleeve(l[3].a,l[3].b,8.95f,9.2f,.71f,pants);
            box(m.foot[i]+m.axes.f*4,{25,13,14},boot,m.axes);
            box(m.hand[i],{12,11,14},dark,m.body);
            V upper=unitV(l[0].b-l[0].a);
            sleeve(l[0].a+upper*8,l[0].a+upper*10,10.5f,10.5f,1,color);
            if(near){
                box(l[3].a+m.axes.f*6,{9,14,16},dark,m.axes);
                box(m.foot[i]+m.axes.f*5-V{0,0,5},{26,13.7f,4},dark,m.axes);
                if(close){
                    oval(l[0].a,{23,21,22},coat,m.body);
                    V palm=unitV(l[1].b-l[1].a);V side=m.body.r*(i?1.f:-1.f);
                    sleeve(m.hand[i]-palm*11,m.hand[i]-palm*7,7.8f,7.9f,1,vest);
                    oval(m.hand[i],{14,12,15},boot,m.body);
                    for(int k=-1;k<=2;k++){
                        V finger=m.hand[i]+palm*6+U*(2.35f*k-1.2f);
                        bar(finger+side*4,finger+palm*2-side*1,2.13f,2.3f,k%2?boot:dark);
                    }
                    oval(m.hand[i]-side*5+U*3,{6,6,9},boot,m.body);
                    oval(l[3].a+m.axes.f*8,{9,16,18},vest,m.axes);
                    oval(l[0].b,{18.3f,17,18},coat,m.body);
                    V thigh=l[2].a*.54f+l[2].b*.46f;
                    box(thigh+side*9,{13,6,19},dark,m.axes);
                    box(thigh+side*12+U*5,{13,4,5},vest,m.axes);
                    oval(m.foot[i]+m.axes.f*11,{16,13,11},boot,m.axes);
                    sleeve(l[3].b,l[3].b+unitV(l[3].a-l[3].b)*11,8.5f,8.7f,1,boot);
                    box(m.chest+R*(i?19.f:-19.f)-U*14,{12,6,15},dark,m.body);
                }
            }
        }
        // A small contact shadow stays on the ground when the runner jumps.
        V base=r.p+V{0,0,2.5f};
        for(int i=0;i<12;i++){
            auto tip=[&](int k){return base+m.axes.apply({36*std::cos(Tau*k/12),23*std::sin(Tau*k/12),0});};
            uint32_t ink=0x615e4e;
            triangles.insert(triangles.end(),{{base,{0,0,1},0x3f4038},{tip(i),{0,0,1},ink},{tip(i+1),{0,0,1},ink}});
        }
    }
