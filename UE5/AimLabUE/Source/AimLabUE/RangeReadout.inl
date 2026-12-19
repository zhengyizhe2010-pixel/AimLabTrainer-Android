    void townHUD(){
        const float x0=width*.165f+58,y0=99,w=161,h=131;
        rect(x0-3,y0-3,w+6,h+6,Ink,.89f);
        auto px=[&](float x){return x0+w*(x-xlo)/(xhi-xlo);};
        auto py=[&](float y){return y0+h*(y-ylo)/(yhi-ylo);};
        rect(x0,y0,w,h,0x31423b,.84f);
        rect(x0,py(-436),w,py(436)-py(-436),0x65736b,.78f);
        for(float x:{-289.f,888.f,2573.f})rect(px(x-200),y0,11,h,0x65736b,.78f);
        for(auto a:homes){
            float x=px(a.x-a.sx*.5f),y=py(a.y-a.sy*.5f);
            rect(x,y,px(a.sx)-px(0),py(a.sy)-py(0),0xb49278);
            rect(x,y,px(a.sx)-px(0),2,0xe6c89f);
        }
        for(auto a:fences)rect(px(a.x-a.sx*.5f),py(a.y-a.sy*.5f),
            std::max(2.f,px(a.sx)-px(0)),std::max(2.f,py(a.sy)-py(0)),0xd2c6a8);
        for(V a:groves)ring(px(a.x),py(a.y),3.1f,3.5f,0x789452);
        for(auto& r:crowd)if(r.hp)ring(px(r.p.x),py(r.p.y),1.9f,2.3f,0xff916a);
        V dir=Axes::rotation(yaw).f;float x=px(pos.x),y=py(pos.y);
        ring(x,y,4,4,Mint);
        line(x,y,x+dir.x*13,y+dir.y*13,3,Mint);
        rect(x0-3,y0+h+3,w+6,31,Ink,.88f);
        text(x0+10,y0+h+19,16,"人机 24",Cloud,0);
        text(x0+w-10,y0+h+19,16,"击倒 "+num(knockouts),Mint,2);
    }
    void indicators(){
        V camera=eye();auto basis=view();
        float zoomScale=height/(2*tanHalfVertical());
        auto project=[&](V p,float& x,float& y){
            V rel=p-camera;float d=rel.dot(basis.f);
            if(d<3)return false;
            x=width*.5f+rel.dot(basis.r)*zoomScale/d;
            y=height*.5f-rel.dot(basis.u)*zoomScale/d;
            return x>16&&x<width-16&&y>12&&y<height-16;
        };
        if(cfg.site==2){
            V busy[botCount];int used=0;
            for(int k=0;k<botCount;k++){
                int i=lastVictim<0?k:(k+lastVictim)%botCount;
                auto& b=crowd[i];if(!b.hp)continue;
                float x=0,y=0;
                V at=b.base()+V{0,0,207};
                if(!project(at,x,y)||x<105||x>width-105||y<117)continue;
                V d=at-camera;float dist=std::sqrt(d.dot(d));
                bool hero=b.hp<100||std::abs(x-width/2)<38;
                bool clash=false;
                for(int k2=0;k2<used;++k2)if(std::abs(x-busy[k2].x)<(hero?72:59)&&std::abs(y-busy[k2].y)<31)clash=true;
                if(clash || (y<270 && x>width*.165f+35 && x<width*.165f+247))continue;
                if(receipts&&visualTime-notices[(receipts-1)%10].birth<2.05f&&std::abs(x-width*.5f)<215&&y<158)continue;
                if(!hero&&dist>1930)continue;
                if(dist>3400)continue;
                V n;uint32_t surface;
                V to=b.base()+V{0,0,138}-camera;float stop=std::sqrt(to.dot(to));
                if(stop<1||wallContact(camera,to*(1/stop),stop,n,surface))continue;
                busy[used++]={x,y,0};
                float w=hero?66:42;
                rect(x-w*.5f-2,y-3,w+4,9,Ink,.94f);
                rect(x-w*.5f,y-1,w*b.hp*.01f,5,b.hp>45?Mint:0xff916a);
                if(hero){
                    rect(x-28,y-22,56,20,Ink,.91f);
                    text(x,y-12,15,num(b.hp)+" HP",Cloud);
                }
            }
        }
        // A surface icon stays visible after the muzzle effect and follows
        // the most recent mark on a moving plate. No icon for open sky.
        if(shots&&lastFX().material>=0){
            auto& shot=lastFX();float age=visualTime-shot.birth;
            V p=shot.impact;
            if(count && shot.plate&&cfg.site!=2){
                const auto& scar=scars[(cursor+maxMarks-1)%maxMarks];
                if(scar.target>=0)p=marks[scar.target].p+scar.at;
            }
            float x=0,y=0;
            if(age<.85f&&project(p,x,y)){
                float opacity=cap((.85f-age)*4,0,1);
                float size=8+std::max(0.f,1-age*7)*7;
                ring(x,y,size,3.6f,Ink,opacity);
                ring(x,y,size,1.7f,shot.plate?0xffd282:Cloud,opacity);
                ring(x,y,2,3,0x201b1b,opacity);
                for(int i:{-1,1})line(x+i*size*.6f,y-i*size*.6f,x+i*size*1.28f,y-i*size*1.28f,1.8f,Cloud,opacity);
            }
        }
        for(int j=0;j<10 && j<receipts;j++){
            const auto& q=notices[(receipts-1-j)%10];
            float age=visualTime-q.birth;
            if(age>1.04f)break;
            float x=0,y=0;
            if(project(q.point,x,y)){
                x=cap(x+45+17.f*((receipts-j)%2),60,width-58);
                y=cap(y-24-age*69-j*8,103,height-70);
                Color fg=q.hp==0?Flame:(q.region==HelmetZone||q.region==InnerRing)?0xffdc77:Cloud;
                float opacity=cap((1.04f-age)*3.9f,0,1);
                text(x+1.6f,y+2,27,"-"+num(q.damage),Ink,1,opacity);
                text(x,y,27,"-"+num(q.damage),fg,1,opacity);
            }
        }
        if(!receipts)return;
        const auto& q=notices[(receipts-1)%10];
        if(visualTime-q.birth>2.05f)return;
        float cx=width*.5f,cy=112;
        std::string health=q.hp<0?"命中":q.hp?"HP "+num(q.hp)+" / 100":"击倒   0 HP";
        rect(cx-176,cy-22,352,44,Ink,.9f);
        rect(cx-176,cy-22,4,44,q.hp==0?Flame:Mint);
        text(cx-157,cy,19,q.entity>=0?"#"+num(q.entity+1,2)+"  "+zoneName(q.region):std::string("圆靶  ")+zoneName(q.region),Cloud,0);
        text(cx-16,cy,23,"-"+num(q.damage),0xffb879);
        text(cx+154,cy,18,health,q.hp==0?Flame:Mint,2);
    }
    void equipmentMenu(float left,float y){
        const char* labels[]={"装备","头","胸","腹","臂","腿","靶心","内环","外环"};
        text(left+7,y+115,17,labels[0],Mist,0);
        for(int k=0;k<8;k++)text(left+266+k*60,y+115,16,labels[k+1],k>4?0xffc179:Mist);
        for(int i=0;i<equipmentCount;i++){
            float top=y+136+72*i;
            const auto& g=device(i);bool chosen=cfg.gear==i;
            rect(left,top,856,64,chosen?0x245451:Slate,.94f);
            rect(left,top,5,64,g.accent);
            text(left+19,top+21,21,g.name,Cloud,0);
            text(left+19,top+46,15,std::string(g.held?"连发   ":"单发   ")+num(g.cells)+" 发",Mist,0);
            for(int j=0;j<8;j++)text(left+266+60*j,top+32,20,num(pointsFor(i,j)),j>4?0xffce8e:Cloud);
            tile(left+737,top+10,107,44,chosen?"使用中":"选用",GearAt+i,chosen,18);
            hot(left,top,856,64,GearAt+i);
        }
        text(left+4,y+518,16,"每次命中的基础扣血值     /     人机 100 HP     /     圆靶单独计分",Mint,0);
        text(left+855,y+518,14,"音效  elevenlabs.io  +  CC0",Mist,2);
    }
