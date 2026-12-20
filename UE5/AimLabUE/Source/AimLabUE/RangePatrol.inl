    // Attach the carried prop to the very same basis as the wrists and muzzle.
    // The long silhouette survives even when a figure is only a few pixels tall.
    void patrolKit(const RunRig& m,int id,bool near,bool close,bool far){
        constexpr uint32_t trim[]={0xe1aa5c,0x67c6c2,0xe59045,0xeab356,0x9ac2b3,0xad9bcd};
        const uint32_t rail=Steel|0x4d5761,hull=Steel|0x2c3742,grip=Rubber|0x19212a,
                       accent=trim[id%6],band=Steel|accent;
        auto block=[&](float x,float z,V size,uint32_t shade,float y=0.f,float tilt=0.f){
            box(m.grip(x,y,z),size,shade,m.rifle.local(Axes::rotation(0,tilt)));
        };
        auto pipe=[&](float a,float b,float z,float w,uint32_t shade){
            rod(m.grip(a,0,z),m.grip(b,0,z),w,shade);
        };
        block(10,-2,{21,6,10},grip);
        block(31,0,{25,7.4f,10},hull);
        block(52,.25f,{20,6.8f,7.3f},rail);
        block(38,-11,{8,6.05f,17},grip,0,.13f);
        if(!near)block(72,0,{20,3.4f,3.4f},hull);
        if(far)return;
        block(2,-2,{4,7.2f,14.5f},hull);
        block(28,-9,{5.7f,4.9f,13.7f},grip,0,-.18f);
        block(48,4.5f,{29,3.6f,1.45f},grip);
        block(31,6.6f,{12,4.6f,3.13f},rail);
        block(31,10,{11,5.4f,5.7f},grip);
        block(59,.6f,{3.8f,7.6f,8.2f},band);
        if(!near)return;
        pipe(RunRig::tip,RunRig::tip+.28f,0,3.27f,rail);
        pipe(RunRig::tip+.28f,RunRig::tip+.38f,0,2.61f,grip);
        if(close){
            oval(m.grip(36.96f,0,10),{.73f,4.46f,4.53f},Visor|0x558988,m.rifle);
            for(float side:{-1.f,1.f}){
                block(34,-.56f,{9,.39f,1.47f},grip,side*3.77f);
                block(34,-.49f,{6,.17f,.29f},band,side*4);
                block(53,3.36f,{14,.28f,.26f},hull,side*3.44f);
            }
        }
        pipe(61,76,0,2.77f,rail);
        pipe(74,RunRig::tip,0,4.1f,hull);
        pipe(78,80,0,4.25f,band);
        block(38.9f,-17.2f,{8.6f,6.46f,3.5f},band,0,.13f);
        block(11,3.34f,{14.3f,6.8f,2.64f},rail);
        block(62,5,{1.3f,2,5.8f},grip);
        block(36.5f,10,{.44f,4.3f,4.38f},Visor|0x56b3a9);
        for(float s:{-1.f,1.f}){
            block(33,2.2f,{14,1.1f,2.2f},rail,s*3.63f);
            block(25,2.2f,{4,1.29f,2.38f},band,s*3.63f);
            if(close){
                for(int k=0;k<4;k++)block(44.5f+3.65f*k,1.5f,{2.44f,.61f,1.8f},grip,s*3.42f);
                block(11,-2,{10.5f,.56f,4.7f},hull,s*3.06f);
                block(6.5f,-2,{2,.8f,5.1f},band,s*3.1f);
                for(int j=0;j<3;j++)block(36.5f+j*1.95f,-10,{.74f,.59f,9},rail,s*3.12f,.13f);
            }
        }
        if(!close)return;
        pipe(67,69,0,3.75f,grip);
        pipe(74,75.5f,0,4.35f,rail);
        pipe(81.8f,82.1f,0,2.81f,grip);
        block(31,13,{4,3.9f,1.4f},rail);
        for(int j=0;j<6;j++)block(39+j*3.4f,5.6f,{1.62f,4.3f,.9f},hull);
    }
    void glove(const RunRig& m,int i,bool close){
        V f=m.rifle.f,y=m.rifle.r*(i?1.f:-1.f),u=m.rifle.u,p=m.hand[i];
        constexpr uint32_t hide=Leather|0x302f31,guard=Rubber|0x191f28,tab=Fabric|0x525659;
        box(p+y*1.9f,{10.3f,6.6f,9.67f},hide,m.rifle);
        if(!close)return;
        box(p+y*4.9f,{7.36f,1.82f,6.93f},guard,m.rifle);
        for(int k=0;k<4;k++){
            V a=p+(i?u:f)*(2.28f*k-3.48f);
            V b=a+(i?f:u)*(k==0?3.8f:4.35f);
            bar(b+y*3.63f,b-y*2.96f,2.18f,2.16f,k%2?guard:hide);
            bar(b-y*2.96f,a-y*3.33f,2.11f,2.18f,hide);
            box(a+y*5.8f+(i?f:u)*1.7f,i?V{3.5f,1.2f,1.75f}:V{1.75f,1.2f,3.5f},tab,m.rifle);
        }
        bar(p-f*3.56f+u*1.7f,p-f*1.3f+u*4.8f-y*3.87f,3.67f,3,hide);
    }
