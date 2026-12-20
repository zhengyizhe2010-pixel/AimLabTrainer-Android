        // A controlled scene proves that damage follows a fired projectile.
        // Exercise sighting, arm anchors, obstruction, evasion and respawn.
        {
            Course u;
            auto setup=[&](){
                u.cfg.site=2;u.start(Still,0);u.setWorld({});
                for(auto& n:u.crowd){n.hp=0;n.reset=60;}
                Runner& b=u.crowd[0];b=Runner{};b.p={900,0,0};b.pace=0;
                b.goal={1400,0,0};b.rethink=60;b.jumpIn=60;
                u.threatDelay=.001f;
            };
            auto step=[&](int n){for(int j=0;j<n;j++)u.advance(1/120.f);};
            auto ready=[&](){
                setup();step(2);
                assert(u.shooter==0&&u.health==100&&u.sent==0);
                for(int j=0;j<150&&!u.sent;j++)step(1);
                assert(u.sent==1&&u.health==100&&u.shotPan==2);
                assert(u.incoming[0].live&&u.crowd[0].flash>0&&u.crowd[0].raised>.98f);
                RunRig pose(u.crowd[0]);
                V left=pose.hand[0]-pose.grip(51,-1.6f,-3.9f);
                V right=pose.hand[1]-pose.grip(28,1,-7.1f);
                assert(left.dot(left)+right.dot(right)<.001f);
                assert(u.incoming[0].dir.dot(pose.rifle.f)>.99f);
                assert(u.incoming[0].origin.x<822&&u.incoming[0].origin.x>793);
            };
            ready();step(20);assert(u.health<100&&u.tookHit);
            step(90);assert(u.sent==3&&u.health>=85&&u.health<=88);
            u.threatDelay=9;step(720);assert(u.health==100);
            ready();u.health=1;step(20);
            assert(u.shield>4.8f&&u.health==100&&u.sent==0);
            setup();Scene wall;wall.box({400,0,155},{40,500,320},Stone);
            u.setWorld(wall.solids);step(245);assert(u.sent==0&&u.health==100);
            setup();step(28);assert(u.shooter==0);u.setWorld(wall.solids);
            step(150);assert(u.sent==0&&u.health==100);
            ready();u.pos.y+=165;u.crowd[0].hp=0;u.crowd[0].reset=30;
            step(84);assert(u.sent==1&&u.health==100);
            ready();u.launchFlight(true);step(120);assert(u.health==100&&u.sent==0);
        }
        {
            auto inspectPlants=[](const Scene& scene,int site){
                Scene::Garden zone(site,scene.solids);
                int crowns=0,branches=0;
                for(const auto& plant:scene.solids){
                    auto kind=plant.tint&0xff000000u;
                    if(kind==Leaves){
                        crowns++;
                        assert(zone.room(plant.p)>=Scene::Garden::crown(plant));
                    }else if(kind==Trunk||kind==Bark){
                        branches++;
                        assert(!zone.overlaps(plant.p,Scene::Garden::limits(plant)));
                    }
                }
                assert(crowns>1000&&branches>225);
            };
            Scene court;court.hall(0);
            inspectPlants(court,0);inspectPlants(village,2);inspectPlants(beach,3);
        }
        std::puts("Patrol fire, cover, evasion, recovery and vegetation clearance passed");
