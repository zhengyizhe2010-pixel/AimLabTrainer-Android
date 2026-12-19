            // New original silhouettes. Keep the sight aperture open in first person.
            bool winter=c.cfg.gear==6;
            uint32_t coat=Steel|(winter?0x637583:0x70513f),stripe=Steel|c.gun().accent;
            float front=winter?39.2f:32.2f;
            bevel(-13,12.6f,6.1f,6.5f,.33f,coat);
            bevel(-14,-4,6.57f,3.62f,.37f,gunmetal);
            bevel(-9.1f,12.13f,5.86f,2.89f,-2.88f,grip);
            bevel(12.25f,front,5.38f,5.21f,.93f,winter?coat:gunmetal);
            barrel(front-.85f,tip,1.17f,1.1f,black);
            barrel(tip-6.55f,tip,1.79f,1.1f,gunmetal);
            barrel(tip-.12f,tip+.03f,1.37f,1.1f,black);
            for(int j=0;j<4;j++)barrel(tip-6.41f+j*.56f,tip-6.09f+j*.56f,1.87f,1.1f,black);
            bevel(-27,-24.7f,5.76f,10.49f,-1.62f,grip);
            bevel(-24.8f,-11.43f,5.18f,4.97f,.17f,winter?grip:coat);
            ridges(winter?33:29,-11.3f,3.44f,1.45f,3.88f);
            for(float s:{1.f,-1.f}){
                bar({-17,s*1.7f,-1.4f},{-24.84f,s*1.7f,-5.59f},1.61f,1.64f,gunmetal);
                box({-1.37f,s*3.09f,1.42f},{16.89f,.3f,1.78f},black);
                box({-.3f-2*recoil,s*3.31f,1.46f},{9.38f,.29f,.77f},iron);
                box({3-2*recoil,s*3.44f,1.49f},{1.39f,.62f,1.39f},bright);
                box({8.14f,s*3.11f,-.87f},{6.9f,.25f,1.77f},black);
                for(int j=0;j<3;j++)box({6.4f+j*1.54f,s*3.27f,-.84f},{.86f,.17f,1.25f},stripe,Axes::rotation(0,.45f));
                for(float x:{-12.f,-6.f,2.5f,9.5f,12.f,front-1})bolt(x,s*(x<13?3.1f:2.74f),2.32f,.54f);
                for(int j=0;j<(winter?10:7);j++){
                    float x=14.3f+j*2.38f;
                    box({x,s*2.74f,1.48f},{1.47f,.24f,1.82f},black,Axes::rotation(0,-.37f));
                    box({x,s*2.89f,2.39f},{1.12f,.12f,.14f},iron);
                }
                for(int j=0;j<7;j++)box({-13.f+1.14f*j,s*3.24f,-.49f},{.5f,.33f,1.66f},black,Axes::rotation(0,.27f));
                box({front-3,s*2.69f,-.88f},{5.8f,.41f,.57f},stripe);
            }
            if(winter){
                bevel(2.6f,12.6f,7.78f,12.53f,-9.18f,grip);
                bevel(1.28f,13.2f,8.64f,1.96f,-15.4f,coat);
                bevel(4,12,8.05f,1.22f,-6.37f,gunmetal);
                for(float s:{-1.f,1.f}){
                    for(int j=0;j<4;j++)box({4.34f+2.2f*j,s*3.92f,-10.4f},{.96f,.39f,6.47f},gunmetal);
                    rod({19,s*2.5f,-1.18f},{38,s*2.48f,-2.7f},1.27f,black);
                    box({19,s*2.49f,-1.87f},{3.86f,1.8f,2.1f},iron);
                }
                for(int j=0;j<6;j++)barrel(41+j*.75f,41.31f+j*.75f,1.55f,1.1f,iron);
            }else{
                box({-8.66f,0,-8.94f},{7.41f,4.67f,11.72f},grip,Axes::rotation(0,.17f));
                box({-7.66f,0,-14.53f},{7.95f,4.92f,1.51f},coat,Axes::rotation(0,.17f));
                for(int j=0;j<6;j++)box({-8.37f,0,-6.f-1.31f*j},{6.85f,4.86f,.37f},black,Axes::rotation(0,.17f));
                bar({2.3f,0,-9.91f},{12.32f,0,-3.04f},2.51f,1.52f,coat);
                bevel(14,26,5.89f,2.23f,-1.51f,grip);
                for(int j=0;j<5;j++)barrel(tip-4.1f+.8f*j,tip-3.73f+.8f*j,1.86f,1.1f,black);
            }
            bevel(-5,6,4.87f,1.25f,4.42f,black);
            float span=winter?3.68f:3.11f;
            for(float s:{-1.f,1.f}){
                V a={-.8f,s*span,5.53f},b={-.8f,s*span,9.88f},d={-.8f,s*1.92f,11.53f};
                bar(a,b,1.43f,1.41f,black);bar(b,d,1.41f,1.34f,coat);
                box({1,s*span,5.56f},{5.7f,1.23f,1.67f},black);
                box({-1.91f,s*span,5.6f},{.19f,.7f,.62f},stripe);
                if(winter){
                    bar(a+V{4,0,0},b+V{4,0,0},1.18f,1.08f,gunmetal);
                    bar(b,b+V{4,0,0},1.2f,1.15f,iron);
                    bar(b+V{4,0,0},d+V{4,0,0},1.1f,1.12f,coat);
                }
            }
            box({winter?1.2f:-.8f,0,11.53f},{winter?5.11f:1.45f,4.45f,1.14f},coat);
