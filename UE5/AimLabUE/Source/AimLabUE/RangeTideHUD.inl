    void islandHUD(){
        float x0=width*.165f+58,y0=99,w=161,h=131;
        rect(x0-3,y0-3,w+6,h+6,Ink,.89f);
        auto px=[&](float x){return x0+w*(x+19300)/38600;};
        auto py=[&](float y){return y0+h*(y+18800)/37600;};
        rect(x0,y0,w,h,0x15556d,.91f);
        // Scanline map generated once from the same survey as the beach.
        struct Chart{
            struct Row{int l,r;};
            Row coastlines[64]{};
            Chart(){
                for(int j=0;j<64;j++){
                    int l=80,r=0;
                    for(int i=0;i<80;i++){
                        if(earth(i*482.5f-19300,j*587.5f-18800)>0){l=std::min(i,l);r=i;}
                    }
                    coastlines[j]={l,r};
                }
            }
        };
        static const Chart chart;
        for(int j=0;j<64;j++){
            auto v=chart.coastlines[j];if(v.r<v.l)continue;
            float l=x0+v.l*w/80,t=y0+j*h/64,len=(v.r-v.l+1)*w/80;
            rect(l-1,t,len+2,2.8f,0xd8c698);
            if(len>7)rect(l+1,t,len-2,2.6f,0x5c825a);
        }
        for(auto a:cottages)rect(px(a.x)-2,py(a.y)-2,4,4,0xffdfa2);
        for(auto& b:crowd)if(b.hp)ring(px(b.p.x),py(b.p.y),1.4f,2.3f,0xff8058);
        V dir=Axes::rotation(yaw).f;float x=px(pos.x),y=py(pos.y);
        ring(x,y,5,3,Ink);ring(x,y,3,4,Mint);
        line(x,y,x+dir.x*12,y+dir.y*12,2.5f,Cloud);
        rect(x0-3,y0+h+3,w+6,31,Ink,.88f);
        text(x0+8,y0+h+19,16,"人机 24",Cloud,0);
        text(x0+w-8,y0+h+19,16,"击倒 "+num(knockouts),Mint,2);
    }
    void lifeBar(){
        float x=width*.377f,y=height-62,w=std::max(203.f,std::min(width*.19f,305.f));
        Color hue=health<=30?0xff774c:health<61?0xffcd72:Mint;
        if(damageAge<.65f){
            float a=std::remainder(threatAngle-yaw,Tau),cx=width*.5f,cy=height*.5f;
            for(int k=-6;k<6;k++){
                float f=a+k*.048f;
                line(cx+134*std::sin(f),cy-134*std::cos(f),cx+134*std::sin(f+.048f),cy-134*std::cos(f+.048f),6,Flame,1-damageAge/.65f);
            }
        }
        rect(x-w/2,y-24,w,48,Ink,.82f);
        rect(x-w/2+15,y-9,17,5,hue);rect(x-w/2+21,y-15,5,17,hue);
        text(x-w/2+42,y-6,18,num(health)+" / 100",Cloud,0);
        const char* status=shield>0?"重生保护":swimming?(swimFast?"快速游泳":"慢速游泳"):
            inside()?"室内":health<100&&damageAge>4.25f?"恢复中":"HP";
        text(x+w/2-14,y-6,16,status,hue,2);
        rect(x-w/2+13,y+9,w-26,7,Slate);
        rect(x-w/2+13,y+9,(w-26)*health*.01f,7,hue);
        for(int i=1;i<5;i++)rect(x-w/2+13+(w-26)*i/5,y+9,2,7,Ink,.63f);
    }
    void sight(){
        float x=width*.5f,y=height*.5f,r=height*.39f;
        rect(0,0,x-r,height,Ink,.68f);rect(x+r,0,x-r,height,Ink,.68f);
        for(int i=0;i<96;i++){
            float z=r*(float(i)/48-1),dy=std::sqrt(std::max(0.f,r*r-z*z));
            rect(x+z,0,r/48+.16f,y-dy,Ink,.68f);
            rect(x+z,y+dy,r/48+.16f,y-dy,Ink,.68f);
        }
        ring(x,y,r,10,0x071017);ring(x,y,r-7,1.9f,0x9fb4b7);
        for(int s:{-1,1}){
            line(x+s*5,y,x+s*r,y,1.3f,Ink);
            line(x,y+s*5,x,y+s*r,1.3f,Ink);
            line(x+s*r*.63f,y,x+s*r,y,4,Ink);
            for(int j=1;j<10;j++){
                float k=j*17*s,len=j%3?4:8;
                line(x+k,y-len,x+k,y+len,1.5f,Ink);line(x-len,y+k,x+len,y+k,1.5f,Ink);
            }
        }
        rect(x-1.6f,y-1.6f,3.2f,3.2f,Flame);
        if(hit>0)ring(x,y,14,2.7f,Flame);
        text(x,y+r-43,17,"M200   /   4X",Cloud);
    }
