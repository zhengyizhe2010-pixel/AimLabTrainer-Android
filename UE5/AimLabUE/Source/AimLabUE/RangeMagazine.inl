    // Shaped lower frames, fluted surfaces and two independently animated props.
    void feedMesh(const Course& c){
        auto spec=c.magStyle();
        auto pose=c.exchange();
        V origin=root;Axes basis=frame;
        uint32_t paint=Steel|c.gun().accent;
        bool pistol=c.cfg.gear==2;
        uint32_t cover=Rubber|0x242a2d,edge=Steel|0x141a20,wear=Steel|0x555d60;
        auto draw=[&](V move,Axes angle,bool seated){
            root=origin+basis.apply(pose.slot+move);frame=basis.local(angle);
            float width=spec.width,depth=spec.depth,height=spec.height;
            const float dx=spec.bow;
            float top=pistol?4:1;
            int rows=c.cfg.gear==1?9:6;
            auto axisAt=[&](float t){return Axes::rotation(0,std::atan(2*dx*t/height));};
            auto center=[&](float t){return V{dx*t*t,0,-height*t};};
            for(int j=0;j<rows;j++){
                float t=(j+.5f)/rows;
                V p=center(t);
                Axes b=axisAt(t);
                float h=(height/rows+.19f)/b.f.x;
                float w=width*(.956f+.046f*t);
                box(p,{w,depth-.57f,h},cover,b);
                box(p,{w-.57f,depth,h},cover,b);
                for(float s:{-1.f,1.f}){
                    for(float side:{1.f,-1.f}){
                        V at=p+b.apply({s*(w*.5f-.247f),side*(depth*.5f-.247f),0});
                        box(at,{.69f,.32f,h},wear,b.local(Axes::rotation(-s*side*.7854f)));
                    }
                    int grooves=width<5?2:4;
                    for(int k=0;k<grooves;k++){
                        float along=w*((k+.5f)/grooves-.5f)*.84f;
                        V rib=p+b.apply({along,s*(depth*.5f+.041f),0});
                        box(rib,{.70f,.14f,h},edge,b);
                        box(rib+b.f*.35f,{.085f,.16f,h},wear,b);
                    }
                }
            }
            for(float t:{.21f,.75f,.935f}){
                Axes a=axisAt(t);
                box(center(t),{width+.20f,depth+.43f,.63f},t>.9f?wear:edge,a);
            }
            box(center(1),{width+.72f,depth+.87f,1.25f},edge,axisAt(1));
            box(center(1)+axisAt(1).u*.48f,{width+.79f,depth+.93f,.19f},paint,axisAt(1));
            // Upper inset is exposed only while the magazine is detached.
            if(!seated){
                box({0,0,top*.49f},{width*.88f,depth*.83f,top},wear);
                for(float s:{-1.f,1.f})box({0,s*depth*.39f,top},{width*.87f,.39f,1.08f},edge);
                box({0,0,top},{width*.73f,depth*.61f,.34f},cover);
            }
        };
        if(pose.oldVisible)draw(pose.oldShift,pose.oldAngle,pose.oldShift.z>-.65f);
        if(pose.newVisible)draw(pose.newShift,pose.newAngle,pose.newShift.z>-.65f);
        root=origin;frame=basis;
        // Distinct material breaks, captive pins and painted serial ticks.
        for(float side:{-1.f,1.f}){
            float x=pistol?7.4f:3.7f;
            float y=side*(pistol?2.29f:c.cfg.gear<2?2.97f:3.14f);
            float z=pistol?1.68f:2.51f;
            box({x,y,z},{pistol?4.15f:6.52f,.15f,.79f},edge);
            for(int j=0;j<8;j++)box({x+(j-3.5f)*.43f,y+side*.12f,z},{.13f,.12f,.22f+.27f*(j%3==1)},j==0?paint:wear);
            V point={pistol?-2.14f:-7.38f,y,pistol?.61f:1.36f};
            tube(point,1.18f,.32f,edge,Axes::rotation(0,0,Tau*.25f));
            tube(point+V{0,side*.17f,0},.81f,.23f,wear,Axes::rotation(0,0,Tau*.25f));
            box(point+V{0,side*.34f,0},{.41f,.1f,.13f},edge,Axes::rotation(0,.54f));
            if(!pistol){
                V q={spec.x,y,-2.14f};
                box(q,{spec.width+.36f,.56f,1.55f},cover);
                box(q+V{0,side*.27f,-.49f},{spec.width+.16f,.18f,.13f},wear);
                for(int k=-1;k<=1;k++)
                    box(q+V{float(k),side*.32f,.19f},{.61f,.12f,.56f},k?wear:paint,Axes::rotation(0,.29f));
            }
        }
    }
