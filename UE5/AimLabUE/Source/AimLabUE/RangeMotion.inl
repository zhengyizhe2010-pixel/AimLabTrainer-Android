    // Sprint is an extension of the original stick so old layouts still fit.
    bool sprintStick=false,sprinting=false;
    float gaitPace=0,sprintMix=0,slideLeft=0,slideMix=0,slideRecovery=0;
    double duckAt=-4,travelClock=0;
    V slideVector;
    static constexpr float slideDuration=.76f;
    static constexpr double twoTaps=.32;
    bool sliding()const{return slideLeft>0;}
    void resetMotion(){
        sprintStick=sprinting=false;
        gaitPace=sprintMix=slideLeft=slideMix=slideRecovery=0;
        duckAt=-4;slideVector={};
    }
    void stanceTap(double stamp=-1){
        if(screen!=Live || swimming || sliding() || lift>1 || liftSpeed>0)return;
        // Android event time is independent of dropped rendering frames.
        const double now=stamp>=0?stamp:double(travelClock);
        const double gap=now-duckAt;
        if(gap>=0 && gap<=twoTaps+.000001 && slideRecovery<=0){
            duckAt=-4;duck=false;zoom=false;sprinting=false;
            V dir=Axes::rotation(yaw).apply({forward,right,0});
            if(dir.dot(dir)<.02f)dir=velocity.dot(velocity)>75*75?velocity:Axes::rotation(yaw).f;
            slideVector=dir*(1.f/std::max(.001f,std::sqrt(dir.dot(dir))));
            slideLeft=slideDuration;slideRecovery=slideDuration+.34f;
            return;
        }
        duckAt=now;
        duck=!duck;
    }
    void moveSelf(float d){
        travelClock+=d;slideRecovery=std::max(0.f,slideRecovery-d);
        const float pull=std::sqrt(right*right+forward*forward);
        sprinting=!swimming&&sprintStick&&forward>.5f&&!duck&&!zoom&&!sliding()&&!firing&&refill<=0&&lift<=0;
        sprintMix=smooth(sprintMix,sprinting?1.f:0.f,12,d);
        float rate=duck?174.f:zoom?212.f:sprinting?634.f:403.f;
        swimFast=swimming&&sprintStick&&pull>.5f;
        if(swimming){
            rate=swimFast?431.f:209.f;
            float oldStroke=stroke;
            stroke=std::remainder(stroke+d*(pull<.04f?2.1f:swimFast?7.9f:4.7f),Tau);
            if(pull>.1f && (oldStroke<0)!=(stroke<0))splash=true;
        }
        wet=swimming?1.f:std::max(0.f,wet-d*.088f);
        float k=pull<.042f?0:rate/std::max(1.f,pull);
        V desired=Axes::rotation(yaw).apply({forward*k,right*k,0});
        if(sliding()){
            float t=slideLeft/slideDuration;
            float glide=179+654*t*(.82f+.18f*t);
            velocity=slideVector*glide+desired*(.14f*(1-t));
            slideLeft=std::max(0.f,slideLeft-d);
        }else velocity=velocity+(desired-velocity)*(1-std::exp(-(swimming?6.f:k>0?17.f:22.f)*d));
        V intended=pos+velocity*d;
        if(cfg.site>=2)travelSurface(intended);
        else {pos.x=cap(intended.x,-437,474);pos.y=cap(intended.y,-753,753);}
        if(pos.x!=intended.x)velocity.x=0;
        if(pos.y!=intended.y)velocity.y=0;
        float magnitude=std::sqrt(velocity.dot(velocity));
        if(sliding()&&magnitude<80.f)slideLeft=0;
        slideMix=smooth(slideMix,sliding()?1.f:0.f,sliding()?21:13,d);
        speed=cap(magnitude/403,0,1.08f)*(1-slideMix);
        // Advance by distance, not render frames. At very low speed shorten
        // the step instead of swinging the ankle through a full running arc.
        gaitPace=smooth(gaitPace,cap((magnitude-164.f)/318,0,1),13,d);
        float stride=147+43*gaitPace+74*sprintMix;
        walk+=Tau*std::min(3.f,magnitude/std::max(72.f,stride*cap(magnitude/215,.41f,1.f)))*d
            *(1-slideMix)*(lift>2?.31f:1.f);
        if(walk>10000)walk=std::fmod(walk,Tau*100);
        liftSpeed-=(liftSpeed>0?1100.f:1590.f)*d;lift+=liftSpeed*d;
        if(lift<0)lift=liftSpeed=0;
        crouch=smooth(crouch,duck?1.f:0.f,sliding()?26:13,d);
        crouch=std::min(crouch,1-slideMix);
    }
