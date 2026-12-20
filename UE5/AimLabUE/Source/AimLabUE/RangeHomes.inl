    void dwelling(Lot lot,int id,bool sea){
        root={lot.x,lot.y,sea?earth(lot.x,lot.y):0};frame={};
        HousePlan plan(lot);
        float a=plan.a,b=plan.b,l=plan.run,k=plan.side;
        const uint32_t cream=Plaster|0xffefce,wood=Timber|0xa56840,night=Steel|0x263f42;
        const uint32_t cloth=Fabric|(id%3==0?0x35847f:id%3==1?0xc77550:0x607e9e);
        const uint32_t roof=Tile|(id%3==0?0xb65334:id%3==1?0x38656f:0xc47543);
        // Both end doors are open. Sills, piers and lintels leave real apertures.
        for(int face=0;face<4;face++){
            frame=Axes::rotation(face*Tau*.25f);
            float x=-(face%2?b:a),w=face%2?a:b;
            for(int floor=0;floor<2;floor++){
                float z=317.f*floor;uint32_t surface=Plaster|lot.tone;
                bool door=floor==0&&!(face%2);
                float opening=door?101:0;
                auto panel=[&](float from,float to,float height,float depth){
                    if(to>from)box({x,(from+to)*.5f,z+height+depth*.5f},{23,to-from,depth},surface);
                };
                for(float s:{1.f,-1.f}){
                    float y=s*w*.594f;
                    float half=w*.154f;
                    panel(std::min(s*opening,y-s*half),std::max(s*opening,y-s*half),0,317);
                    panel(std::min(y+s*half,s*w),std::max(y+s*half,s*w),0,317);
                    panel(y-half,y+half,0,91);panel(y-half,y+half,234,83);
                    for(float sign:{-1.f,1.f})
                        box({x,y+sign*half,z+162},{27,9,151},night);
                    box({x,y,z+91},{39,half*2+20,9},cream);
                    box({x,y,z+235},{31,half*2+15,10},cream);
                    box({x,y,z+204},{13,half*2,5},night);
                    box({x-16,s*(w-14),z+159},{14,27,318},cream);
                    if(!floor&&door){
                        box({x,s*99,119},{32,12,238},wood);
                        box({x-24,s*122,180},{16,16,31},night);
                        box({x-32,s*122,181},{5,13,18},0xffca6b,{},true);
                    }
                }
                if(door){
                    panel(-101,101,237,80);
                    box({x,0,239},{35,212,13},wood);
                    box({x-40,0,264},{116,256,10},roof,Axes::rotation(0,.135f));
                    for(int n=-5;n<=5;n++)box({x-94,22.f*n,246},{8,21,17},n%2?cream:cloth);
                    box({x-14,0,268},{4,96,39},night);
                    digit({x-17,-14,268},26,(id+1)/10,0xf6ddad,true);
                    digit({x-17,14,268},26,id+1,0xf6ddad,true);
                }
            }
            box({x,0,307},{34,w*2+22,15},cream);
        }
        frame={};
        box({0,0,-7},{a*2,b*2,18},Timber|0xd39c66);
        box({0,0,635},{2*a+73,2*b+73,24},cream);
        hip(0,0,653,b*2+77,a*2+77,141+12*(id%4),roof);
        box({a*.52f,-b*.31f,711},{71,73,244},Brick|0xac7954);
        box({a*.52f,-b*.31f,837},{82,86,14},night);
        box({0,(-b+k)*.5f,308},{2*a,b+k,18},Timber|0xc7996e);
        for(float s:{1.f,-1.f})box({s*(l+a)*.5f,(k+b)*.5f,308},{a-l,b-k,18},wood);
        // Ash treads, side stringers, dado wall and guard rail.
        box({0,k,155},{2*l,11,310},Plaster|0xd9c4a0);
        for(int j=0;j<17;j++){
            float x=-l+(j+.5f)*2*l/17,z=(j+1)*317.f/17;
            box({x,k+86,z-10},{l*2/17+1,166,20},wood);
            box({x-l/17+1,k+86,z},{3,166,2},cream);
        }
        bar({-l,b-19,80},{l,b-19,397},7,8,wood);
        for(int j=-4;j<=4;j++)box({l*j*.25f,k,354},{7,7,93},night);
        box({0,k,401},{l*2+13,9,9},wood);
        box({0,k-7,157},{205,6,147},wood);
        box({0,k-11,157},{188,4,130},0x4c8897);
        box({0,k-14,127},{187,3,57},0x224e55);
        tube({43,k-19,184},42,4,0xf7ce84,Axes::rotation(0,0,Tau/4));
        for(int j=0;j<5;j++)box({-63+31.f*j,k-17,130},{49,5,49},0x316768,Axes::rotation(0,.75f));
        box({0,-b+195,3.5f},{370,307,2},Fabric|0xb34f36);
        box({0,-b+195,4.9f},{346,284,1.4f},Fabric|0xdab480);
        box({0,-b+195,5.8f},{328,269,1},Fabric|0x3f5b60);
        // Sofa, cushions and coffee table.
        box({0,-b+74,24},{246,97,36},cloth);
        box({0,-b+35,62},{245,30,91},cloth,Axes::rotation(0,0,.1f));
        for(int i=-1;i<=1;i++)box({69.f*i,-b+81,47},{66,75,18},cloth);
        for(float s:{-1.f,1.f}){
            box({s*114,-b+77,54},{24,99,48},cloth);
            box({s*78,-b+67,79},{39,20,41},Fabric|0xf3d798,Axes::rotation(s*.2f,s*.28f,-.15f));
            for(float t:{1.f,-1.f})box({s*67,-b+231+t*32,27},{8,8,50},night);
        }
        box({0,-b+231,55},{164,84,9},wood);
        box({16,-b+235,61},{42,29,4},0xdad1ac,Axes::rotation(.27f));
        tube({-35,-b+243,69},14,21,cream);
        // Upstairs bedroom, bedside lamps and cabinets.
        box({0,-b+100,342},{245,160,46},wood);
        box({0,-b+100,379},{235,151,29},Fabric|0xf0e7da);
        box({32,-b+100,395},{172,152,11},cloth);
        box({-92,-b+100,402},{48,118,17},Fabric|0xfcf4de);
        for(int i=0;i<2;i++){
            float x=(i?-1:1)*(a-49),z=i*317.f;
            box({x,-b+152,z+95},{66,198,185},wood);
            for(int j=0;j<3;j++){
                box({x+(i?34.f:-34.f),-b+152,z+34+60*j},{7,183,51},Timber|0xdfad71);
                box({x+(i?40.f:-40.f),-b+152,z+39+60*j},{8,39,6},night);
            }
            tube({x,-b+177,z+217},5,64,night);
            tube({x,-b+177,z+249},50,38,0xffcf84,{},true);
            tube({0,0,z+286},5,34,night);
            tube({0,0,z+265},71,11,0xffedb1,{},true);
        }
        frame={};root={};
    }
