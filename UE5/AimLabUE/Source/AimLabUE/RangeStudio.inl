    // An independent indoor arena with a vaulted roof, a mezzanine and five
    // inset bays. The service areas stay clear of the player and target rails.
    void studio(){
        triangles.clear();solids.clear();frame={};root={};spin=947527u;
        constexpr uint32_t dark=Steel|0x27323c,rail=Steel|0x536678,slate=Rubber|0x253343,
            ivory=Stone|0xbfbcb2,wood=Timber|0xae754b,brass=Steel|0xb77b42,deck=Stone|0x747b82,
            signal=0xf29739,ice=0x86e8ff,warm=0xffdb9e,white=0xedf8ff;
        auto strip=[&](V p,V s,uint32_t color){box(p,s,color,{},true);};
        auto arch=[&](float a){return V{0,1031.f*std::sin(a),406+360.f*std::cos(a)};};
        constexpr int sections=26;
        constexpr float half=Tau*.25f;
        box({427,0,-18},{2590,2070,36},deck);
        box({404,0,-78},{42000,42000,62},Stone|0x34434a);
        box({0,0,0},{11800,11800,11800},Sky|0x9fc3d9);
        // Barrel vault, suspended beams and two continuous skylights.
        for(int j=0;j<sections;j++){
            float step=Tau*.5f/sections;
            V a=arch(j*step-half),b=arch((j+1)*step-half);
            V vec=b-a,mid=(a+b)*.5f;
            float angle=std::atan2(vec.z,vec.y),l=std::sqrt(vec.dot(vec));
            bool skylight=(j>=8&&j<=9)||(j>=16&&j<=17);
            box(mid+V{391,0,0},{2598,l+3,16},skylight?0xc3e8f7:slate,Axes::rotation(0,0,angle),skylight);
            if(!skylight)box(mid+V{391,0,-11},{2598,l*.8f,8},j%2?dark:rail,Axes::rotation(0,0,angle));
            for(float x:{-788.f,-428.f,-68.f,292.f,652.f,1012.f,1372.f,1620.f}){
                rod(a+V{x,0,-18},b+V{x,0,-18},17,dark);
                if(j>4&&j<21)rod(a+V{x,0,-45},b+V{x,0,-45},6,rail);
                if(!(j%2))rod(a+V{x,0,-45},a+V{x,0,1},6,rail);
            }
        }
        for(float y:{-702.f,-364.f,0.f,364.f,702.f}){
            box({400,y,510},{2460,14,14},dark);
            for(int j=0;j<6;j++){
                float x=-540+360.f*j;
                for(float sign:{-1.f,1.f})rod({x+sign*90,y,510},{x+sign*90,y,621},3,rail);
                box({x,y,494},{225,46,16},dark);
                strip({x,y,484},{204,36,5},std::abs(y)>460?warm:white);
                strip({x-112,y,493},{3,42,9},std::abs(y)>460?warm:ice);
            }
        }
        for(float s:{-1.f,1.f}){
            float y=s*1021;
            box({391,y,215},{2498,34,434},dark);
            box({391,s*998,93},{2484,23,174},rail);
            box({391,s*977,166},{2506,25,15},dark);
            strip({391,s*964,166},{2506,3,5},ice);
            for(int j=0;j<7;j++){
                float x=-668+351.f*j;
                box({x,s*971,289},{328,15,163},Glass|0x385373);
                box({x,s*979,91},{311,27,107},j%2?wood:slate);
                for(int k=-2;k<=2;k++)box({x+61*k,s*961,294},{5,15,177},dark);
                strip({x,s*969,395},{278,18,8},warm);
                float q=x-171;
                box({q,s*962,215},{29,68,431},rail);
                box({q,s*925,147},{36,14,72},brass);
                bar({q,s*949,353},{q,s*697,540},18,19,dark);
                for(float z:{250.f,362.f})box({x,s*956,z},{323,16,7},rail);
            }
            box({370,s*968,9},{2418,74,16},slate);
            strip({377,s*926,10},{2413,6,3},warm);
            for(int j=0;j<3;j++)rod({-820,s*(911-21.f*j),413},{1590,s*(911-21.f*j),413},12,j?rail:brass);
            // Angled timber acoustic panels in both corners.
            for(int j=0;j<15;j++){
                float q=j*13.f;
                box({1376.f+q,s*(951-q*.51f),194},{11,19,383},wood,Axes::rotation(-s*.46f));
            }
            for(float x:{-583.f,770.f,1380.f}){
                box({x,902*s,41},{129,88,82},slate);
                for(float k:{-46.f,46.f})box({x+k,902*s,42},{9,91,84},rail);
                strip({x,857*s,52},{45,3,6},signal);
            }
            // Marked floor paths outside the active lanes.
            box({419,s*806,1},{2340,130,2},slate);
            for(int j=-3;j<9;j++){
                float q=162.f*j;
                for(float d:{-1.f,1.f})bar({q,s*806+d*24,2.5f},{q+25,s*806,2.5f},6,1,signal);
            }
        }
        box({1655,0,378},{54,2050,774},slate);
        box({1621,0,85},{37,1971,170},dark);
        // Header, bay numbers and overhead carrier tracks.
        box({1609,0,416},{48,1978,126},dark);
        for(int i=-2;i<=2;i++){
            float y=i*289.f;
            box({1585,y,197},{36,271,381},Rubber|0x213142);
            for(int k=0;k<18;k++)
                box({1563,y,18.f+k*19},{14,268,12},k%2?dark:rail,Axes::rotation(0,.29f));
            for(float s:{-1.f,1.f}){
                box({1551,y+s*134,194},{43,15,394},dark);
                strip({1529,y+s*134,235},{4,4,222},ice);
                strip({1529,y+s*134,74},{4,4,64},warm);
            }
            box({1532,y,369},{42,259,60},dark);
            strip({1508,y,336},{7,217,7},i==0?signal:ice);
            digit({1508,y-19,46+322},38,0,white,true);
            digit({1508,y+19,368},38,i+3,i==0?warm:white,true);
            for(float d:{-1.f,1.f}){
                box({1072,y+d*41,423},{880,12,17},rail);
                box({1040,y+d*118,1},{846,4,2},ivory);
            }
            box({1040,y,1},{861,17,2},dark);
            box({1040,y,2.4f},{862,4,.8f},brass);
            for(int j=0;j<5;j++)box({720.f+j*155,y,2.5f},{46,30,1},dark);
        }
        for(float s:{-1.f,1.f}){
            box({1514,s*812,185},{54,125,370},slate);
            for(int j=0;j<7;j++)
                box({1481,s*813,66+j*38.f},{9,99,11},brass,Axes::rotation(0,0,s*.31f));
            box({1500,s*690,445},{51,552,15},rail);
            strip({1471,s*690,442},{8,514,6},warm);
        }
        // Observation booth, rear wall, display and maintenance door.
        box({-852,0,379},{36,2060,780},slate);
        box({-811,0,233},{57,1552,181},Glass|0x476879);
        for(int j=-4;j<=4;j++)box({-775,170.f*j,231},{17,15,205},rail);
        for(float z:{148.f,309.f})box({-780,0,z},{38,1610,14},rail);
        strip({-763,0,332},{13,1479,7},warm);
        for(int i=-4;i<=4;i++)box({-811,193.f*i,69},{74,189,134},wood);
        for(float s:{-1.f,1.f})strip({-769,681*s,221},{10,12,134},ice);
        for(int j=-3;j<=3;j++){
            float x=j*157.f;
            box({x,0,.17f},{2,1496,.27f},dark);
        }
        box({505,0,1},{17,1500,1.88f},brass);
        for(int k=-28;k<=28;k++)
            box({505,k*26.f,2.23f},{18,9,1},dark,Axes::rotation(-.39f));
    }
