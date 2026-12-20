    bool swimming=false,swimFast=false,splash=false,tookHit=false;
    float stroke=0,wet=0;
    int health=100;
    float damageAge=10,threatDelay=4,regen=0,shield=0,threatAngle=0;
    bool island()const{return cfg.site==3;}
    bool inside()const{return cfg.site>=2&&building(pos,island(),12)!=nullptr;}
    bool scoped()const{return cfg.gear==7&&focus>.68f&&screen!=Inspect&&screen!=Flight;}
    bool afloat()const{return swimming&&screen!=Inspect;}
    void landing(){
        if(island()){
            pos={0,12600,0};pos.z=earth(pos);
            yaw=-.155f;pitch=-.036f;
        }
        swimming=swimFast=splash=tookHit=false;stroke=wet=0;
        health=100;damageAge=10;threatDelay=5;regen=shield=0;
    }
    void travelSurface(V intended){
        bool sea=island();
        walkTo(pos,{intended.x,pos.y,0},sea);
        walkTo(pos,{pos.x,intended.y,0},sea);
        // Hysteresis avoids chattering across the boundary of two wavelets.
        bool before=swimming;
        swimming=sea&&pos.z+lift<(swimming?-98.f:-119.f);
        if(before!=swimming)splash=true;
        if(swimming){
            zoom=firing=duck=sprinting=false;slideLeft=lift=liftSpeed=0;salvo=0;
            pos.z=-116;
        }else swimFast=false;
    }
    void vitality(float d){
        damageAge+=d;shield=std::max(0.f,shield-d);
        if(health<100&&damageAge>4.25f){
            regen+=15*d;int points=int(regen);regen-=points;health=std::min(100,health+points);
        }
        if((threatDelay-=d)>0||shield>0||swimming)return;
        threatDelay=.37f;
        V from=head();float nearest=1730;
        int source=-1;
        for(int i=0;i<botCount;i++){
            const auto& b=crowd[i];
            if(!b.hp||b.struck>.05f)continue;
            V rel=b.base()+V{0,0,139}-from;
            float range=std::sqrt(rel.dot(rel));
            if(range<3||range>nearest)continue;
            V normal;uint32_t surface=0;
            if(wallContact(from,rel*(1/range),range,normal,surface))continue;
            nearest=range;source=i;
        }
        if(source<0)return;
        // A single exposure timer for the whole group. Cover breaks line of
        // sight, grants recovery and prevents damage stacking in a crowd.
        auto& npc=crowd[source];npc.flash=.17f;
        V offset=npc.p-pos;
        threatAngle=std::atan2(offset.y,offset.x);
        tookHit=true;damageAge=0;regen=0;threatDelay=2.6f+.27f*(source%4);
        health=std::max(0,health-(nearest<730?13:9));
        if(!health){
            pos=velocity={};yaw=pitch=lift=liftSpeed=0;zoom=duck=false;cancel();resetMotion();
            landing();shield=5;streak=0;cells=gun().cells;refill=0;
        }
    }
    bool shoreContact(V origin,V direction,float& distance,V& normal,uint32_t& finish)const{
        if(!island()||distance<=3)return false;
        if(direction.z>=0&&origin.z>920)return false;
        float prev=1;
        for(float t=std::min(24.f,distance);;t=std::min(distance,t+42)){
            V p=origin+direction*t;
            if(p.z<=std::max(0.f,earth(p))){
                float lo=prev,hi=t;
                for(int k=0;k<10;k++){
                    float m=(lo+hi)*.5f;V q=origin+direction*m;
                    if(q.z>std::max(0.f,earth(q)))lo=m;else hi=m;
                }
                if(hi<2.1f)return false;
                distance=hi;V q=origin+direction*hi;
                finish=earth(q)<0?27u:earth(q)<109?28u:9u;
                normal=finish==27?V{0,0,1}:coastNormal(q);return true;
            }
            if(t>=distance|| (p.z>920&&direction.z>=0))break;
            prev=t;
        }
        return false;
    }
