        // Purely visual surface pass. Preserve the open sight picture,
        // animated exchange, projectile origin and all original item poses.
        {
            const int id=c.cfg.gear;
            const uint32_t enamel=Steel|c.gun().accent;
            const float widths[]={2.79f,2.79f,2.29f,3.03f,3.03f,3.09f,3.09f,3.43f};
            const float height[]={1.18f,1.16f,1.53f,-.67f,-.74f,-.83f,-.83f,.52f};
            const float center[]={3.38f,3.38f,4.68f,4.23f,4.23f,-.69f,-.69f,5.36f};
            const float rim[]={1.54f,1.54f,1.06f,1.32f,1.32f,1.79f,1.79f,1.92f};
            const float h=pistol?1.72f:1.1f;
            barrel(tip+.04f,tip+.28f,rim[id],h,gunmetal);
            barrel(tip+.28f,tip+.36f,rim[id]*.83f,h,iron);
            barrel(tip+.36f,tip+.4f,rim[id]*.69f,h,Rubber|0x090d11);
            // Enamel number plate, cut-metal edge, and a recessed stripe.
            const float x=center[id]-(pistol?1.9f*recoil:0),z=height[id],w=widths[id];
            for(float s:{-1.f,1.f}){
                box({x,s*w,z},{6.52f,.19f,1.62f},iron);
                box({x,s*(w+.11f),z},{6.24f,.1f,1.43f},black);
                box({x-1.36f,s*(w+.18f),z+.21f},{2.88f,.07f,.18f},enamel);
                for(int i=0;i<4;i++)
                    box({x-2.58f+.65f*i,s*(w+.18f),z-.27f},{.39f,.08f,.19f},i==3?enamel:iron);
            }
            const bool inset=!external||c.screen==Inspect||c.cfg.rate<3;
            if(inset){
                V oldRoot=root;Axes oldFrame=frame;
                root=oldRoot+frame.apply({x+1.39f,-w-.21f,z});
                frame=frame.local(Axes::rotation(-Tau*.25f));
                digit({0,0,0},.97f,0,bright,false);
                digit({0,.81f,0},.97f,id+1,bright,false);
                root=oldRoot;frame=oldFrame;
                for(float s:{-1.f,1.f}){
                    for(int j=0;j<5;j++){
                        float k=-3.96f-j*1.09f;
                        box({1+(k+5.4f)*.264f,s*2.21f,k},{3.94f,.13f,.32f},Rubber|0x161a1b,Axes::rotation(0,.057f*s));
                    }
                }
            }
            if(id==7){
                // Convex coated glass, a rubber eyecup and segmented grip.
                barrel(-13.86f,-13.34f,3.62f,9.36f,grip);
                barrel(-14,-13.86f,3.34f,9.36f,iron);
                barrel(-14.11f,-14,3.18f,9.36f,black);
                oval({-14.08f,0,9.36f},{.69f,5.96f,5.96f},Visor|0x376f84);
                oval({25.1f,0,9.36f},{.65f,7.34f,7.34f},Visor|0x498884);
                barrel(-7.44f,-7.26f,3.78f,9.36f,Steel|0xb69259);
                barrel(17.3f,17.68f,4.48f,9.36f,iron);
                barrel(24.44f,24.7f,4.44f,9.36f,gunmetal);
                for(int i=0;i<(inset?32:16);i++){
                    float a=Tau*i/(inset?32:16);
                    V v{0,3.81f*std::cos(a),3.81f*std::sin(a)};
                    box(v+V{-10.6f,0,9.36f},{4.36f,.19f,.24f},i%4?gunmetal:iron,Axes::rotation(0,0,a));
                    if(inset){
                        V d={std::cos(a),std::sin(a),0};
                        box(V{3,0,14.4f}+d*1.76f,{i%4?.38f:.66f,.126f,.07f},i%4?bright:enamel,Axes::rotation(a));
                    }
                }
                for(float s:{-1.f,1.f}){
                    bar({-30,s*3.03f,4.12f},{-16,s*3.03f,4.12f},.37f,.38f,Leather|0x987454);
                    tube({3,s*2.78f,9.36f},4.42f,2.37f,black,normalAxes({0,s,0}));
                    tube({3,s*4.09f,9.36f},3.88f,.54f,iron,normalAxes({0,s,0}));
                    tube({3,s*4.49f,9.36f},3.16f,.29f,gunmetal,normalAxes({0,s,0}));
                    box({3,s*4.69f,9.36f},{1.98f,.12f,.24f},bright,Axes::rotation(0,-.51f));
                }
            }else if(id==4){
                for(int j=0;j<24;j++){
                    float a=j*Tau/24;
                    box({-7.5f,3.92f*std::cos(a),8.1f+3.92f*std::sin(a)},
                        {.33f,.41f,.88f},j%6?iron:enamel,Axes::rotation(0,0,a));
                }
            }else if(ak){
                for(float s:{-1.f,1.f}){
                    box({-20.64f,s*2.82f,1.79f},{7.75f,.13f,.22f},Timber|0xc5854a);
                    box({-24.47f,s*2.78f,.51f},{.55f,.36f,4.22f},Steel|0x998464);
                    rod({18.1f,s*2.96f,-1.6f},{33.28f,s*2.96f,-1.6f},.27f,Timber|0x5a3324);
                }
            }else if(pistol){
                box({-5.11f-1.9f*recoil,0,2.97f},{.12f,2.58f,.18f},iron);
                for(float s:{-1.f,1.f})
                    box({5.3f-1.9f*recoil,s*2.24f,2.84f},{16,.15f,.16f},iron);
            }else{
                for(float s:{-1.f,1.f}){
                    float front=id==3?27.f:id==6?37.f:id==5?30.f:33.f;
                    for(int j=0;j<3;j++)
                        box({front-.88f*j,s*(id>=5?2.76f:2.89f),2.39f},
                            {.32f,.13f,.93f},j?iron:enamel,Axes::rotation(0,.37f));
                    box({-23.05f,s*2.8f,-.93f},{2.7f,.49f,.57f},gunmetal);
                }
            }
        }
