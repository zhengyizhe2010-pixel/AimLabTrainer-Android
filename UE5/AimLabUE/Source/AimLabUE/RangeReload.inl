    // All transforms are local to the animated game prop. One set of curves is
    // shared by the support wrist, both cameras and the two magazine meshes.
    static float curve(float t,float a,float b){
        float u=cap((t-a)/(b-a),0,1);return u*u*(3-2*u);
    }
    float reloadProgress()const{
        return screen==Inspect||refill<=0?0.f:cap(1-refill/gun().fill,0,1);
    }
    float reloadLift()const{
        float t=reloadProgress();
        return curve(t,0,.24f)*(1-curve(t,.755f,1));
    }
    struct MagStyle {float x,z,width,depth,height,bow;};
    MagStyle magStyle()const{
        static constexpr MagStyle specs[]={
            {8.8f,-2.9f,7.15f,4.45f,13.75f,1.5f},
            {9.0f,-2.8f,7.25f,4.46f,15.87f,6.53f},
            {1.4f,-4.1f,4.12f,3.41f,7.85f,.65f},
            {8.3f,-2.84f,4.28f,4.19f,15.4f,-1.09f},
            {8.3f,-3.1f,8.28f,4.87f,9.3f,.45f},
            {-8.8f,-3.0f,7.32f,4.67f,12.89f,1.1f},
            {7.7f,-3.33f,10.45f,7.78f,13.61f,.34f},
            {8.5f,-3.5f,9.1f,5.23f,9.8f,.23f}
        };return specs[cfg.gear];
    }
    struct Exchange {
        V slot,oldShift,newShift,grasp;
        Axes oldAngle,newAngle;
        float grip=0;
        bool oldVisible=false,newVisible=true;
    };
    Exchange exchange()const{
        Exchange out;
        const auto spec=magStyle();out.slot={spec.x,0,spec.z};
        float t=reloadProgress();
        if(t<=0)return out;
        float free=curve(t,.20f,.39f),drop=curve(t,.365f,.59f);
        float reach=curve(t,.105f,.232f),feed=curve(t,.49f,.78f);
        float open=1-curve(t,.78f,.934f);
        float travel=cfg.gear==2?9.9f:13.35f;
        out.oldVisible=t<.58f;out.newVisible=t>.428f;
        out.oldShift={2*free+3*drop,-2.8f*free+24*drop,-travel*free-52*drop};
        out.newShift={-4.4f*(1-feed),(1.5f+6.5f*curve(t,.4f,.55f))*(1-feed),
                      -(travel+6.f)*(1-feed)+.4f*std::sin(curve(t,.76f,.826f)*Tau*.5f)};
        if(!thirdPerson()&&t>.34f){
            float conceal=1-curve(t,.421f,.553f);
            out.newShift=out.newShift+V{0,20,-15}*conceal;
        }
        out.oldAngle=Axes::rotation(-.15f*free+.7f*drop,-.11f*free-1.76f*drop,.16f*free+1.46f*drop);
        out.newAngle=Axes::rotation(.17f*(1-feed),-.31f*(1-feed),.18f*(1-feed));
        float exchange=curve(t,.34f,.49f);
        V pull={2*free,-2.8f*free,-travel*free};
        out.grasp=out.slot+pull*(1-exchange)+out.newShift*exchange+
            V{spec.bow*.5f,-.5f*spec.depth-3.19f,-spec.height*.72f};
        out.grip=reach*open;
        return out;
    }
    // Separate lifetime from the short-lived flash pool. The two ballistic
    // hops end with a low-speed roll. No per-frame scene physics queries.
    struct Shell {
        V start,velocity;
        float born=-100,floor=0,first=0,h1=0,h2=0,angle=0,spin=0;
        bool small=false,rang=false;
        float rest()const{return first+h1+h2;}
        V at(float age)const{
            float t=std::max(0.f,age);
            if(t<first)return start+velocity*t-V{0,0,490*t*t};
            float u=t-first,slide=std::min(u,h1+h2);
            float roll=cap(u-slide,0,.54f);
            float dist=first+.39f*slide+.146f*roll*(1-roll/.54f*.5f);
            float up=u<h1?490*u*(h1-u):u<h1+h2?490*(u-h1)*(h1+h2-u):0;
            return {start.x+velocity.x*dist,start.y+velocity.y*dist,floor+up};
        }
        Axes axis(float t)const{
            float a=angle+spin*std::min(t,rest())*.62f;
            float b=(1-curve(t,first-.056f,first))*(1.11f+spin*t);
            if(t>=first)b=.77f*std::sin((t-first)*26)*(1-curve(t,first,rest()));
            return Axes::rotation(a,b,Tau*.25f+.82f*std::sin(b));
        }
    };
    static constexpr int maxShells=48;
    Shell shells[maxShells];
    int casingCursor=0;
    void eject(const ShotFX& shot){
        Shell& item=shells[casingCursor++%maxShells];
        item=Shell{};item.small=shot.gear==2;
        item.start=shot.pose.side;item.born=visualTime;
        auto axes=Axes::rotation(yaw);
        item.velocity=axes.apply({-25.f+shot.rnd(0)*54,110.f+shot.rnd(2)*65,119.f+shot.rnd(1)*58})+velocity*.21f;
        item.angle=yaw+shot.rnd(3)*Tau;
        item.spin=19.f+shot.rnd(4)*22;
        item.floor=1.04f;
        if(cfg.site==2&&std::abs(item.start.y)>436&&std::abs(item.start.x+289)>200&&
                std::abs(item.start.x-888)>200&&std::abs(item.start.x-2573)>200)item.floor=-2.f;
        if(island()||inside())item.floor=pos.z+1.f;
        float v=item.velocity.z;
        float strike=std::sqrt(v*v+1960*std::max(0.f,item.start.z-item.floor));
        item.first=(v+strike)/980;
        item.h1=(.44f+.14f*shot.rnd(5))*strike/980;
        item.h2=item.h1*.36f;
        // Keep the throw inside nearby side cover.
        V flat={item.velocity.x,item.velocity.y,0};
        float speedXY=std::sqrt(flat.dot(flat));
        if(speedXY>1){
            V normal;uint32_t material;
            float limit=speedXY*(item.first+.39f*(item.h1+item.h2)+.04f);
            float stop=limit;
            if(wallContact(item.start,flat*(1/speedXY),stop,normal,material)){
                float scale=cap((stop-1.4f)/limit,0,1);
                item.velocity.x*=scale;item.velocity.y*=scale;
            }
        }
    }
    void shellAudio(){
        for(auto& item:shells)if(!item.rang&&item.born>=0&&visualTime-item.born>=item.first){
            item.rang=true;
            if(screen==Live&&visualTime-item.born<item.first+.1f)sound(Tink);
        }
    }
