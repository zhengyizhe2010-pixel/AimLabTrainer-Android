    // Arcade projectiles travel independently of the shooter after launch.
    // Advance against the player capsule each simulation step, even if a frame
    // spans a whole flight. Static geometry sets a hard limit at launch.
    struct Incoming {
        V origin,dir,normal;
        float travelled=0,limit=0,age=0,fade=0;
        int material=-1;
        bool live=false,hit=false;
        V point()const{return origin+dir*travelled;}
    };
    static constexpr int roundsMax=8;
    Incoming incoming[roundsMax];
    int sent=0,shooter=-1,burstLeft=0,shotPan=0,lastShooter=-1;
    float settleAim=0,blockedAge=0;
    V playerCentre()const{return head()-V{0,0,25-12*slideMix};}
    void stopVolley(){
        if(shooter>=0)crowd[shooter].engaging=false;
        shooter=-1;burstLeft=0;settleAim=blockedAge=0;
    }
    void clearShots(){
        stopVolley();
        for(auto& p:incoming)p=Incoming{};
        shotPan=0;lastShooter=-1;sent=0;
    }
    bool unobstructed(V a,V b)const{
        V delta=b-a;float length=std::sqrt(delta.dot(delta));
        if(length<.01f)return true;
        V n;uint32_t material;
        return !wallContact(a,delta*(1/length),length,n,material);
    }
    void chooseShooter(){
        V target=playerCentre(),front=Axes::rotation(yaw).f;
        float best=1e7f;int pick=-1;
        for(int i=0;i<botCount;i++){
            auto& r=crowd[i];
            if(!r.hp||r.struck>.03f||r.z>1)continue;
            V chest=r.base()+V{0,0,142},line=chest-target;
            float dist=std::sqrt(line.dot(line));
            if(dist<138||dist>2420||std::abs(line.z)>dist*.68f)continue;
            float score=dist*(1-.39f*line.dot(front)/dist)+(i==lastShooter?510.f:0.f);
            if(score>=best||!unobstructed(chest,target))continue;
            best=score;pick=i;
        }
        if(pick<0){threatDelay=.15f;return;}
        shooter=pick;crowd[pick].engaging=true;
        settleAim=.43f+.06f*(pick%3);blockedAge=0;burstLeft=3;
    }
    void discharge(Runner& r,const RunRig& rig){
        Incoming& p=incoming[sent%roundsMax];sent++;
        p=Incoming{};p.live=true;
        p.origin=rig.muzzle;
        // A short, readable burst. Its aim is frozen on launch.
        float wobble=std::sin(float(sent*3+shooter*13))*.0065f;
        p.dir=rig.rifle.local(Axes::rotation(wobble,.0035f*std::cos(float(sent*2)))).f;
        p.limit=3020.f;uint32_t mat=0;
        if(wallContact(p.origin,p.dir,p.limit,p.normal,mat))p.material=int(mat);
        V d=p.origin-head();float pan=d.dot(Axes::rotation(yaw).r)/std::sqrt(std::max(.1f,d.dot(d)));
        shotPan=pan<-.28f?1:(pan>.28f?3:2);
        r.flash=.073f;r.kick=1;lastShooter=shooter;
        if(--burstLeft==0){
            stopVolley();threatDelay=1.95f+.16f*(lastShooter%4);
        }else settleAim=.175f;
    }
    bool advanceRounds(float d){
        Segment player{base()+V{0,0,29},head()-V{0,0,7},23,0};
        for(auto& p:incoming){
            p.fade=std::max(0.f,p.fade-d);
            if(!p.live)continue;
            p.age+=d;
            const float next=std::min(p.limit,p.travelled+5450.f*d);
            // Back up by four units to include segment boundaries in the
            // existing ray/capsule routine (its near clip is three units).
            float distance=next-p.travelled+4.f;
            V start=p.point()-p.dir*4;
            if(!shield&&!swimming&&selectLimb(start,p.dir,player,distance)){
                p.travelled+=std::max(0.f,distance-4);p.live=false;p.hit=true;p.fade=.035f;
                V from=p.origin-pos;
                threatAngle=std::atan2(from.y,from.x);tookHit=true;damageAge=0;regen=0;
                health=std::max(0,health-(p.travelled<770?5:4));
                if(!health){
                    pos=velocity={};yaw=pitch=lift=liftSpeed=0;zoom=duck=false;cancel();resetMotion();
                    landing();shield=5;streak=0;cells=gun().cells;refill=focus=kick=0;
                    return false;
                }
            }else{
                p.travelled=next;
                if(next>=p.limit){p.live=false;p.fade=.14f;}
            }
        }
        return true;
    }
    void volleyStep(float d){
        if(!advanceRounds(d))return;
        threatDelay=std::max(0.f,threatDelay-d);
        if(shield>0||swimming){stopVolley();return;}
        if(shooter<0){
            if(threatDelay<=0)chooseShooter();
            return;
        }
        auto& r=crowd[shooter];
        if(!r.hp||!r.engaging||r.struck>.08f){
            stopVolley();threatDelay=.37f;return;
        }
        settleAim-=d;
        if(settleAim>0)return;
        RunRig rig(r);V to=playerCentre()-rig.muzzle;
        float length=std::sqrt(to.dot(to)),along=to.dot(rig.rifle.f);
        if(length>2550||length<52||along<0||r.z>1||r.raised<.98f||
           (to-rig.rifle.f*along).dot(to-rig.rifle.f*along)>18*18 ||
           !unobstructed(rig.chest,rig.stock)||!unobstructed(rig.stock,rig.muzzle)||
           !unobstructed(rig.muzzle,playerCentre())){
            blockedAge+=d;
            if(blockedAge>.38f){stopVolley();threatDelay=.175f;}
            return;
        }
        blockedAge=0;discharge(r,rig);
    }
