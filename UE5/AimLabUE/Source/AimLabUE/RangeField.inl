    // Simulation state is local to this round. Only best scores enter Profile.
    Runner crowd[botCount];
    int knockouts=0,lastVictim=-1,receipts=0;
    Notice notices[10];
    uint32_t townSeed=0x70c12e25u;
    float noise01(){
        townSeed=1664525u*townSeed+1013904223u;
        return float(townSeed>>8)/16777216.f;
    }
    V randomStreet(){
        if(island())return {noise01()*28600-14300,noise01()*24400-12200,0};
        return {xlo+105+(xhi-xlo-210)*noise01(),ylo+105+(yhi-ylo-210)*noise01(),0};
    }
    void decide(Runner& r){
        float arc=0;
        for(int k=0;k<14;k++){
            arc=r.angle+(noise01()-.5f)*(k<5?2.9f:Tau);
            V dir={std::cos(arc),std::sin(arc),0};
            float d=375+noise01()*855;
            while(d>195){
                bool clear=true;
                for(float u=58;u<=d+30;u+=58)if(!accessible(r.p+dir*u,39,island())){clear=false;break;}
                if(clear){
                    r.goal=r.p+dir*d;
                    r.rethink=d/r.pace+.32f;return;
                }
                d*=.61f;
            }
        }
        r.goal=r.p;r.rethink=.07f;
    }
    void spawn(int id,bool first){
        auto& r=crowd[id];V old=r.p;
        V at;float best=-1;
        for(int i=0;i<160;++i){
            V q=randomStreet();
            if(island()){
                if(i<30&&id<10)q=pos+V{(noise01()-.31f)*5450,(noise01()-.67f)*5680,0};
                if(first&&id==0&&i<1)q={1580,12370,0};
                q.z=earth(q);
            }else if(first&&id<6){
                constexpr V startAt[]={{940,-14,0},{1360,-561,0},{858,466,0},{2245,245,0},{1565,634,0},{420,-365,0}};
                q=startAt[id];if(id)q.y+=(noise01()-.5f)*65;
            }
            if(!accessible(q,62,island()))continue;
            float nearest=(q-pos).dot(q-pos);
            if(nearest<340*340 || (!first && (q-old).dot(q-old)<625*625))continue;
            for(int j=0;j<(first?id:botCount);++j)if(j!=id&&crowd[j].hp>0){
                V diff=crowd[j].p-q;nearest=std::min(nearest,diff.dot(diff));
            }
            if(nearest>best){at=q;best=nearest;}
            if(best>180*180)break;
        }
        if(best<=0){
            r.hp=0;r.reset=.04f;return;
        }
        r=Runner{};r.p=at;r.stride=Tau*noise01();
        r.pace=(mode==1?343:mode==3?245:217)+noise01()*111;
        r.jumpIn=.22f+noise01()*3.2f;r.angle=Tau*noise01();
        r.tempo=.88f+.19f*std::abs(std::sin(2.483f*id+.1f));
        r.phase=r.stride;r.groundSpeed=r.pace*.88f;
        decide(r);
        if(!island()&&first&&id==0){r.goal={1120,670,0};r.angle=1.30f;r.jumpIn=2.1f;r.rethink=2.5f;}
    }
    void moveCrowd(float dt){
        for(int i=0;i<botCount;i++){
            Runner& r=crowd[i];
            if(r.hp<=0){r.reset-=dt;if(r.reset<=0)spawn(i,false);continue;}
            r.flash=std::max(0.f,r.flash-dt);r.jumpIn-=dt;r.struck=std::max(0.f,r.struck-dt);r.rethink-=dt;
            if(screen!=Live)r.engaging=false;
            r.kick=smooth(r.kick,0,24,dt);
            bool holding=r.engaging||r.flash>0;
            r.raised=smooth(r.raised,holding?1.f:0.f,holding?10.8f:6.8f,dt);
            if(r.jumpIn<=0 && r.z<=0 && !r.engaging){
                r.vertical=295.f+noise01()*114;
                r.jumpIn=(mode==2?1.12f:2.65f)+noise01()*(mode==2?1.28f:3.5f);
            }
            r.vertical-=(r.vertical>0?1080:1530)*dt;r.z+=r.vertical*dt;
            r.landing*=std::exp(-11*dt);
            if(r.z<0){
                if(r.vertical<-120)r.landing=cap(-r.vertical/387,0,1);
                r.z=0;r.vertical=0;
            }
            if(holding){
                V to=playerCentre()-r.base()-V{0,0,142};
                float dx=std::sqrt(to.x*to.x+to.y*to.y);
                float face=std::atan2(to.y,to.x)-std::asin(cap(10.1f/std::max(70.f,dx),-.15f,.15f));
                float turn=std::remainder(face-r.angle,Tau);
                r.angle=std::remainder(r.angle+cap(turn,-dt*6.4f,dt*6.4f),Tau);
                r.aimPitch=smooth(r.aimPitch,cap(std::atan2(to.z,std::max(dx-9.f,1.f)),-.86f,.86f),18,dt);
                r.scan=smooth(r.scan,0,13,dt);r.turn=smooth(r.turn,0,13,dt);
                r.phase=std::remainder(r.phase+dt*2.2f,Tau);
                r.groundSpeed=smooth(r.groundSpeed,0,17,dt);
                r.stride=std::remainder(r.stride+dt*r.groundSpeed*.035f,Tau);
                r.jumpIn=std::max(r.jumpIn,.48f);r.rethink=.15f;
                continue;
            }
            V diff=r.goal-r.p;diff.z=0;
            if(diff.dot(diff)<85*85||r.rethink<=0){decide(r);diff=r.goal-r.p;diff.z=0;}
            V repel{};
            auto separate=[&](V p,float radius){
                V d=r.p-p;float dd=d.dot(d);
                if(dd<radius*radius && dd>.05f)repel=repel+d*(radius/std::sqrt(dd)-1);
            };
            separate(pos,122);
            for(int j=0;j<botCount;++j)if(i!=j&&crowd[j].hp>0)separate(crowd[j].p,85);
            diff=diff*(1.f/std::max(1.f,std::sqrt(diff.dot(diff))))+repel*.034f;
            float turn=std::remainder(std::atan2(diff.y,diff.x)-r.angle,Tau);
            // Head leads the change of direction. Stride follows travelled distance.
            r.phase=std::remainder(r.phase+dt*r.tempo*2.12f,Tau);
            float pace=r.pace*(.94f+.08f*std::sin(r.phase))*(1-.15f*r.landing);
            float target=pace*(1-.67f*cap(std::abs(turn)/1.43f,0,1));
            r.groundSpeed=smooth(r.groundSpeed,target,(r.groundSpeed>target?13.f:5.7f)*(r.z>0?.28f:1.f),dt);
            r.scan=smooth(r.scan,cap(turn*1.38f+.15f*std::sin(r.phase),-1,1),13,dt);
            float arc=(r.z>0?3.2f:6.4f)*r.tempo*dt;
            r.angle=std::remainder(r.angle+cap(turn,-arc,arc),Tau);
            r.turn=smooth(r.turn,cap(turn,-1,1),8,dt);
            V stepDir={std::cos(r.angle),std::sin(r.angle),0};
            V next=strideOutside(r.p,r.p+(stepDir*r.groundSpeed+repel*3.1f)*dt,33,island());
            float ds=std::sqrt((next-r.p).dot(next-r.p));
            r.stay=ds<dt*50?r.stay+dt:0;
            if(r.stay>.13f){r.goal=r.p-stepDir*226;r.rethink=.63f;r.stay=-.28f;}
            r.p=next;r.stride=std::remainder(r.stride+ds*(.046f-.012f*cap((r.groundSpeed-170)/220,0,1))*r.tempo*(r.z>5?.44f:1.f),Tau);
        }
    }
    int selectRunner(V origin,V ray,float& range,int& region)const{
        int found=-1;float len=ray.dot(ray);
        for(int i=0;i<botCount;i++){
            auto& b=crowd[i];if(!b.hp)continue;
            V d=b.base()+V{0,0,92}-origin;
            float t=d.dot(ray)/len;
            if(t<0||t>range+122||(d-ray*t).dot(d-ray*t)>124*124)continue;
            RunRig rig(b);
            for(auto& limb:rig.parts)if(selectLimb(origin,ray,limb,range)){region=limb.part;found=i;}
        }
        return found;
    }
    void feedback(V p,int entity,int region,int value,int hp){
        notices[receipts++%10]={p,visualTime,entity,region,value,hp};
    }
    void tag(int id,int region,V p){
        auto& b=crowd[id];
        int taken=std::min(b.hp,pointsFor(cfg.gear,region));
        b.hp-=taken;b.struck=.22f;
        if(!b.hp){++knockouts;b.reset=1.15f+noise01()*.58f;}
        lastVictim=id;
        feedback(p,id,region,taken,b.hp);
        bull=region==HelmetZone;
        ++hits;++streak;longest=std::max(longest,streak);
        centers+=bull;score+=taken+(!b.hp?100:0);hit=.22f;sound(!b.hp?Center:Ping);
    }
    Axes upperBody()const{
        float t=screen==Inspect?0:speed*(1-.7f*focus);
        float air=screen==Inspect?0:cap(lift/50,0,1);
        float slide=screen==Inspect?0:slideMix,run=screen==Inspect?0:sprintMix;
        // Aiming turns the whole stance. No opposite pelvis/chest yaw cycles.
        return Axes::rotation(-.23f*slide,
            -.078f*t-run*.079f+slide*.27f+.013f*t*std::sin(walk*2)-.12f*air-.067f*(screen==Inspect?0:crouch),
            slide*.218f-.016f*t*std::sin(walk));
    }
