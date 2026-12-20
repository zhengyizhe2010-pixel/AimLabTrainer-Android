    bool swimming=false,swimFast=false,splash=false,tookHit=false;
    float stroke=0,wet=0,backMix=0,swimPower=0,swimCourse=0;
    // One simulation event per hand entry. The renderer and the Android
    // sound pool sample this latch independently of the display refresh.
    enum WaterCue { EnterSea=1, LeaveSea=2, HandA=4, HandB=8, Flutter=16,
                    Gliding=32, Supine=64, InWater=128 };
    unsigned waterPending=0;
    float dipAge[2]={2,2};
    float backAmount()const{return backMix*backMix*(3-2*backMix);}
    unsigned drainSea(){
        unsigned bits=waterPending;waterPending=0;
        if(!cfg.sound||screen!=Live||!island())return 0;
        if(swimming){
            bits|=InWater;
            if(swimPower>.1f)bits|=Gliding;
            if(backMix>.55f)bits|=Supine;
        }
        return bits;
    }
    void paddle(float d,float pull){
        const float blend=cap((swimFast?1.f:0.f)-backMix,-2.3f*d,2.65f*d);
        backMix=cap(backMix+blend,0,1);
        swimPower=smooth(swimPower,cap(pull*1.54f,0,1),12,d);
        if(pull>.04f){
            float offset=std::remainder(yaw+std::atan2(right,forward)-swimCourse,Tau);
            swimCourse=std::remainder(swimCourse+offset*(1-std::exp(-10.f*d)),Tau);
        }
        float previous=stroke;
        float next=stroke+d*(1.46f+swimPower*(2.55f+1.71f*backAmount()));
        for(float& a:dipAge)a+=d;
        if(pull>.05f&&swimPower>.14f){
            if(previous<Tau*.5f&&next>=Tau*.5f){
                waterPending|=HandA;splash=true;dipAge[0]=0;
            }else if(next>=Tau){
                waterPending|=HandB;splash=true;dipAge[1]=0;
            }
            if(backMix>.7f&&int((previous+.39f)*3/Tau)!=int((next+.39f)*3/Tau))waterPending|=Flutter;
        }
        stroke=next>=Tau?next-Tau:next;
    }
    int health=100;
    float damageAge=10,threatDelay=4,regen=0,shield=0,threatAngle=0;
    bool island()const{return cfg.site==3;}
    bool inside()const{return cfg.site>=2&&building(pos,island(),12)!=nullptr;}
    bool scoped()const{return cfg.gear==7&&focus>.68f&&screen!=Inspect&&screen!=Flight;}
    bool afloat()const{return swimming&&screen!=Inspect;}
    #include "RangeVolley.inl"
    void landing(){
        clearShots();
        if(island()){
            pos={0,12600,0};pos.z=earth(pos);
            yaw=-.155f;pitch=-.036f;
        }
        swimming=swimFast=splash=tookHit=false;stroke=wet=backMix=swimPower=0;swimCourse=yaw;
        waterPending=0;dipAge[0]=dipAge[1]=2;
        health=100;damageAge=10;threatDelay=1.9f;regen=shield=0;
    }
    void travelSurface(V intended){
        bool sea=island();
        walkTo(pos,{intended.x,pos.y,0},sea);
        walkTo(pos,{pos.x,intended.y,0},sea);
        // Hysteresis avoids chattering across the boundary of two wavelets.
        bool before=swimming;
        swimming=sea&&pos.z+lift<(swimming?-98.f:-119.f);
        if(before!=swimming){
            splash=true;waterPending=swimming?EnterSea:LeaveSea;
            backMix=swimPower=stroke=0;swimCourse=yaw;dipAge[0]=dipAge[1]=2;
        }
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
        volleyStep(d);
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
