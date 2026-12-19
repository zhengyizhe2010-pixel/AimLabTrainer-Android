    // A continuous sweep along each digit. The two joint creases are pinched
    // into the mesh. Flattened sides keep the glove seams from reading as beads.
    static constexpr uint32_t hide=Leather|0x564938,welt=Fabric|0x817058,fingerPad=Rubber|0x272c2e;
    void fingerPath(V a,V b,V d,V tip,V across,float radius,bool thumb=false){
        const int sides=10;
        V tangent=unit(tip-d);
        V center[]={a,a+(b-a)*.32f,a+(b-a)*.82f,b,b+(d-b)*.17f,b+(d-b)*.79f,
                    d,d+(tip-d)*.18f,d+(tip-d)*.69f,tip,tip+tangent*(radius*.36f),tip+tangent*(radius*.5f)};
        float widths[]={.79f,1.055f,1.01f,.911f,.98f,.926f,.84f,.904f,.864f,.75f,.51f,.04f};
        std::array<SurfaceVertex,sides> now{},prev{};
        for(int j=0;j<12;j++){
            V dir=unit(unit(center[std::min(j+1,11)]-center[j])+unit(center[j]-center[std::max(0,j-1)]));
            V y=unit(dir.cross(across)),x=unit(y.cross(dir));
            for(int i=0;i<sides;i++){
                float t=Tau*i/sides;
                V n=x*std::cos(t)+y*std::sin(t);
                V p=center[j]+(x*(.97f*std::cos(t))+y*(.86f*std::sin(t)))*(radius*widths[j]);
                V normal=unit(n+dir*(j>=10?(j==11?5.f:.84f):j==9?.34f:0));
                now[i]={m.root+m.frame.apply(p),m.frame.apply(normal),hide};
            }
            if(j)for(int i=0;i<sides;i++){
                int k=(i+1)%sides;
                uint32_t col=j==4||j==7?band:i==0||i==5?welt:j>8?fingerPad:hide;
                if(thumb&&i==0)col=trim;
                prev[i].tint=prev[k].tint=now[i].tint=now[k].tint=col;
                m.triangles.insert(m.triangles.end(),{prev[i],prev[k],now[k],prev[i],now[k],now[i]});
            }
            std::swap(prev,now);
        }
    }
    V wristPoint(bool left)const{
        if(!left)return {-3.97f,3.43f,-7.41f};
        V base=c.cfg.gear==2?V{-2.88f,-4.75f,-7.64f}:V{14.09f,-5.91f,-6.67f};
        auto x=c.exchange();
        return base*(1-x.grip)+x.grasp*x.grip+V{0,-5.6f,-3.6f}*std::sin(x.grip*Tau*.5f);
    }
    void sleeve(V wrist,V elbow,bool left){
        V u=unit(wrist-elbow);Axes b=aligned(u);
        cloth(elbow,wrist-u*2.25f,7.56f,7.28f,shirt,.669f,.69f);
        skin(wrist,b,hide,{{-6,4,3.7f},{-4,4.97f,4.67f},{-3.4f,5.11f,4.66f},
             {-2,4.67f,4.16f},{0,4.14f,3.27f},{1.1f,3.61f,2.94f},{2,1.96f,2}},.82f);
        skin(wrist,b,fingerPad,{{-5.58f,4.61f,4.39f},{-5.36f,5.31f,5.01f},
             {-4.97f,5.45f,5.14f},{-2.26f,5.23f,4.94f},{-2,4.67f,4.31f}},.84f);
        for(float t:{-5.f,-2.38f})skin(wrist,b,welt,{{t-.09f,5.47f,5.13f},{t+.09f,5.47f,5.13f}},.84f);
        if(left){
            V out=unit(V{-1,-1,1}-u*V{-1,-1,1}.dot(u));
            Axes face=aligned(out);
            V watch=wrist-u*3.83f+out*5.03f;
            m.tube(watch,5.87f,1.44f,carbon,face);
            m.tube(watch+out*.75f,5.16f,.33f,metal,face);
            m.tube(watch+out*.95f,4.51f,.26f,0x10262b,face);
            for(int i=0;i<12;i++){
                float t=Tau*i/12;
                V r=face.apply({std::cos(t),std::sin(t),0});
                m.bar(watch+out*1.1f+r*1.76f,watch+out*1.1f+r*2.05f,.12f,.13f,0xa7c9bc);
            }
            for(int i:{-1,1})
                m.bar(watch+out*1.13f,watch+out*1.13f+face.apply({i*.86f,i==1?1.4f:.54f,0}),.17f,.18f,0xeabcd0);
        }
    }
    void hands(){
        V r=wristPoint(false),l=wristPoint(true);
        if(!c.thirdPerson()){
            auto prop=c.pose();
            auto elbowLocal=[&](V fixed,V eyeSpace){
                V p=c.eye()+c.view().apply(eyeSpace)-prop.root;
                V anchor={p.dot(prop.frame.f),p.dot(prop.frame.r),p.dot(prop.frame.u)};
                float t=c.reloadLift();
                return fixed*(1-t)+anchor*t;
            };
            sleeve(r,elbowLocal({-19,15,-25},{9,27,-31}),false);
            sleeve(l,elbowLocal(c.cfg.gear==2?V{-15,-19,-27}:V{-3,-21,-23},{13,-26,-31}),true);
        }
        // A curved, tapered palm on the outside of the rear grip.
        Axes along{{0,1,0},{0,0,1},{1,0,0}};
        skin(r,along,hide,{{-2,.16f,.16f},{-1,2.34f,2.88f},{.7f,2.52f,3.49f,-.32f,.48f},
          {2.1f,2.67f,3.82f,-.57f,1.19f},{3.97f,2.24f,4.15f,-.09f,1.45f},
          {5.32f,1.74f,4.17f,.08f,1.39f},{6.4f,1.28f,3.76f,.06f,1.29f},{7.12f,.58f,2.76f,0,1.17f}},.78f);
        for(int i=0;i<3;i++){
            float z=-4.98f-1.91f*i,q=5.17f-i*.41f;
            fingerPath({1.21f,3.8f,z},{q-.52f,2.81f,z+.04f},{q,.17f,z-.14f},
                       {q-1.16f,-2.51f+.31f*i,z-.11f},{0,0,1},1.09f-i*.052f);
            pad({1.75f,4.81f,z},2.69f,.73f,1.48f,fingerPad,Axes::rotation(-.13f));
        }
        float curl=(c.screen==Live&&c.firing&&c.refill<=0)?.9f:0.f;
        fingerPath({.52f,3.78f,-2.83f},{3.45f,3.7f,-2.85f},{5.66f,2.8f-curl,-2.86f},
                   {6.84f-curl,1.6f-curl*1.7f,-2.67f},{0,0,1},1.02f);
        fingerPath({-2.5f,1.8f,-5.02f},{-3.46f,-1.06f,-3.45f},{-1.3f,-3.22f,-2.77f},
                   {1.69f,-3.07f,-2.19f},{0,0,1},1.33f,true);
        const auto exchange=c.exchange();
        if(exchange.grip>.001f){
            // Palm follows the detachable prop. Fingers close around the front
            // edge as contact is made, then fan out on the return to the stock.
            float pinch=exchange.grip;
            float span=c.magStyle().depth;
            float w=c.magStyle().width*.47f;
            V palm=l+V{-.28f,.38f,.61f};
            skin(palm,along,hide,{{-3,.31f,.38f},{-2.4f,1.89f,2.19f},{-1.27f,2.27f,3.21f,.18f,.3f},
                {1.25f,2.36f,3.95f,.39f,.49f},{3.31f,2.07f,3.98f,.57f,.65f},{4.2f,1.63f,3.47f,1,.78f},
                {4.71f,.72f,2.74f,1.51f,.49f}},.65f);
            for(int k=0;k<4;k++){
                float z=3.27f-1.79f*k;
                V a=palm+V{2,.31f,z};
                V b=palm+V{w+1.06f,1.67f,z-.19f};
                V d=palm+V{w+2.16f-pinch*.96f,3.3f+pinch*1.49f,z-.21f};
                V e=palm+V{w+3.34f-pinch*3.52f,3.77f+pinch*(span-.42f),z-.53f};
                fingerPath(a,b,d,e,{0,0,1},.99f-k*.045f);
                pad(a+V{.31f,-1.99f,-.21f},2.44f,.67f,1.36f,fingerPad);
            }
            fingerPath(palm+V{.71f,.43f,2.1f},palm+V{-1.91f,1.67f,4.59f},
                palm+V{-w-.79f,3.1f,4.78f},palm+V{-w-.75f,4.77f,3.05f},{0,0,1},1.34f,true);
            return;
        }
        if(c.cfg.gear==2){
            skin(l,along,hide,{{-1.74f,.18f,.22f},{-.5f,2,2.58f},{1,2.22f,3.1f,.24f,.36f},
               {3.12f,2,3.48f,.81f,1},{5.58f,1.65f,3.68f,1.3f,1.1f},{7,1.2f,2.79f,1.5f,1}},.77f);
            for(int i=0;i<4;i++){
                float z=-4.1f-1.67f*i,t=6.61f-.52f*i;
                fingerPath({2.06f,-4.2f,z},{t-1,-3.28f,z-.23f},{t,-1.01f,z-.34f},
                           {t-.28f,1.27f,z-.43f},{0,0,1},.94f-i*.036f);
            }
            fingerPath({-2.41f,-4.26f,-5.53f},{.41f,-4.69f,-3.57f},{3.25f,-3.62f,-2.43f},
                       {5.54f,-3.01f,-1.64f},{0,-1,0},1.21f,true);
            return;
        }
        // The heel runs under the fore-end, the thumb along its near side.
        skin(l,along,hide,{{-1.9f,.18f,.13f},{-1,2.43f,2.1f},{.64f,3.02f,2.77f,.65f,.16f},
           {2.11f,3.28f,2.81f,1.17f,.78f},{4.14f,3.47f,2.74f,1.85f,1.32f},
           {6.64f,3.34f,2.26f,2.42f,1.55f},{8.53f,2.78f,1.93f,2.98f,1.7f},
           {10.14f,1.39f,1.38f,3.22f,1.75f},{10.75f,.32f,.46f,3.4f,1.92f}},.78f);
        for(int i=0;i<4;i++){
            float x=17.52f+i*2.21f,k=i==0?-.25f:i==1?.91f:i==2?1.33f:1.05f;
            fingerPath({x,-4.42f,-5.68f},{x+.19f,-1.49f,-4.14f},{x+.25f,2.56f,-3.58f},
                {x-.14f,3.64f,k},{1,0,0},1.025f+i*.032f);
            pad({x,-6.34f+i*.77f,-5.33f},1.73f,1.42f,2.44f,fingerPad,Axes::rotation(.28f,.08f,-.46f));
            m.bar({x-.52f,-6.99f+i*.76f,-5.34f},{x+.37f,-6.73f+i*.76f,-5.34f},.13f,.125f,welt);
        }
        fingerPath({15.14f,-6.07f,-5.03f},{17.36f,-5.34f,-1.84f},{20.68f,-4.39f,.38f},
                   {24.11f,-3.83f,.94f},{0,-1,0},1.36f,true);
        for(int i=0;i<5;i++){
            float t=i*.63f;
            m.bar({16.48f+t,-6.57f+t*.28f,-2.57f+t*.7f},{16.83f+t,-6.48f+t*.28f,-2.31f+t*.7f},.1f,.1f,trim);
        }
    }
