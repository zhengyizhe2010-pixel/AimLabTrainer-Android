    {
        using namespace Loft;
        UI t;t.resize(1560,720);t.act(ChooseMode);
        auto click=[&](int x,int y){t.touch(1,0,float(x),float(y));t.touch(1,2,float(x),float(y));};
        click(859,300);assert(t.chosenSite==3);click(923,551);assert(t.island());
        t.act(ChooseGear);click(1112,571);assert(t.cfg.gear==7&&t.screen==Live);
        t.start(Mixed,0);
        Scene beach;beach.hall(3);
        assert(beach.triangles.size()>100000&&landscape().trees.size()>120);
        t.setWorld(beach.solids);
        assert(t.pos.z>0&&t.pos.z<200);
        for(auto& b:t.crowd)assert(b.hp==100&&earth(b.p)>0);
        t.yaw=Tau*.25f;t.forward=1;t.sprintStick=true;
        for(int i=0;i<24;i++)t.advance(.2f);
        assert(t.swimming&&t.swimFast&&t.head().z>0&&t.splash);
        assert(t.dormant(Pulse)&&!t.dormant(Stick));
        t.splash=false;
        t.emitPulse();t.jump();t.stanceTap();assert(t.shots==0&&!t.duck&&!t.liftSpeed);
        t.sprintStick=false;
        for(int i=0;i<5;i++)t.advance(.2f);
        float slow=t.velocity.y;
        t.sprintStick=true;
        for(int i=0;i<5;i++)t.advance(.2f);
        assert(slow>180&&slow<225&&t.velocity.y>slow*1.8f);
        t.yaw=-Tau*.25f;
        for(int i=0;i<64&&t.swimming;i++)t.advance(.15f);
        assert(!t.swimming&&t.pos.z>=-98);
        t.start(Still,0);t.cfg.third=0;t.pitch=-.74f;t.emitPulse();
        assert(t.count==1&&t.scars[0].normal.z>.75f);
        t.launchFlight(true);auto before=t.crowd[0].p;
        for(int i=0;i<30;i++)t.advance(.1f);
        assert((before-t.crowd[0].p).dot(before-t.crowd[0].p)>10&&t.health==100);
        t.back();
        t.start(Mixed,30);t.score=211;t.finish();
        assert(t.cfg.isleBest[Mixed][0]==211&&t.cfg.townBest[Mixed][0]==0);
        Profile legacy=t.cfg;legacy.site=2;legacy.gear=4;
        assert(t.restore(&legacy,offsetof(Profile,isleBest))&&t.cfg.isleBest[Mixed][0]==0);
        t.cfg.site=2;t.cfg.gear=7;t.cfg.third=1;t.setWorld(village.solids);t.start(Mixed,0);
        t.emitPulse();assert(t.hits==1&&t.knockouts==1&&t.notices[0].damage==100);
        for(int j=0;j<5;j++)assert(pointsFor(7,j)==100);
        t.start(Still,0);t.threatDelay=.001f;t.advance(.01f);
        assert(t.health<100&&t.tookHit);
        t.threatDelay=9;
        for(int j=0;j<25;j++)t.advance(.24f);
        assert(t.health==100);
        t.start(Still,0);t.health=1;t.threatDelay=.001f;t.advance(.01f);
        assert(t.shield>4.8f&&t.health==100);
        // Test the steps from inside both doors, including the return trip
        // down the same continuous ramp. No teleport between floors.
        // The spatial lookup must not skip boundary trunks.
        for(auto tr:landscape().trees){
            assert(landscape().blocked(tr,34));
            assert(landscape().blocked(tr+V{-55,55,0},34));
        }
        for(int g=0;g<equipmentCount;++g){
            Course probe;probe.cfg.gear=g;probe.speed=1;
            float hip=probe.spread();probe.focus=1;
            assert(probe.spread()<hip*.37f);
            probe.speed=0;assert(probe.spread()==0);
        }
        int completed=0;
        auto traverse=[&](Lot h,bool sea){
            float bottom=sea?earth(h.x,h.y):0.f;
            HousePlan floor(h);
            for(float side:{-1.f,1.f}){
                V q={h.x+side*(floor.a+55),h.y,bottom};
                auto go=[&](float x,float y){
                    for(int i=0;i<620;i++){
                        float dx=h.x+x-q.x,dy=h.y+y-q.y;
                        if(std::abs(dx)+std::abs(dy)<.1f)return true;
                        if(!walkTo(q,q+V{cap(dx,-4,4),cap(dy,-4,4),0},sea))return false;
                    }
                    return false;
                };
                if(!go(-floor.a+72,0))continue;
                assert(go(-floor.a+72,floor.side+83));
                assert(go(floor.a-76,floor.side+83));
                assert(std::abs(q.z-bottom-317)<.05f);
                assert(go(floor.a-76,0));assert(go(0,0));
                assert(go(floor.a-76,0));assert(go(floor.a-76,floor.side+83));
                assert(go(-floor.a+72,floor.side+83));assert(go(-floor.a+72,0));
                assert(std::abs(q.z-bottom)<.05f);
                assert(go(side*(floor.a+55),0));completed++;return;
            }
            std::printf("Blocked entry %.0f %.0f\n",h.x,h.y);assert(false);
        };
        for(auto h:homes)traverse(h,false);
        for(auto h:cottages)traverse(h,true);
        assert(completed==24);
        for(int rate=0;rate<6;rate++)for(int quality=0;quality<3;quality++){
            t.cfg.rate=rate;t.cfg.quality=quality;t.start(Still,0);t.jump();float elapsed=0;
            do{float delta=1.f/fpsLimit(rate);t.advance(delta);elapsed+=delta;}while(t.lift>0&&elapsed<1.f);
            assert(elapsed>.58f&&elapsed<.71f&&t.lift==0&&t.cfg.valid());
        }
        std::puts("Tide: coastal navigation, speed, 24 homes, all 18 rate/quality pairs, M200, legacy saves, health and recovery passed");
    }
