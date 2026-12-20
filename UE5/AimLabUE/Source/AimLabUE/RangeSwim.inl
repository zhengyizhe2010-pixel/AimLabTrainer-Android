    void swim(){
        m.frame=yaw;m.root=origin;
        float t=c.stroke,amount=cap(travel*1.96f,.12f,1),rise=std::sin(2*t)*2.2f;
        V shoulder{12*amount,0,113+rise},hip=shoulder+V{-40*amount,0,-48+29*amount};
        cloth(hip,shoulder,13.5f,18,shirt,1.17f,.85f);
        Axes lean=Axes::rotation(0,-.97f*amount,.13f*std::sin(t));
        m.frame=yaw.local(lean);m.root=origin+yaw.apply(shoulder)-m.frame.apply(shoulder);
        armor(shoulder+V{0,0,-13});
        m.frame=yaw;m.root=origin;
        head(shoulder+V{6,0,9});
        for(float s:{-1.f,1.f}){
            float p=t+(s>0?0:Tau*.5f),w=std::sin(p),a=std::cos(p);
            V arm=shoulder+V{0,20*s,s*w*4};
            V elbow=arm+V{25*a*amount,s*(14+3*w),22*w*amount-9};
            V hand=elbow+V{24*std::cos(p-.51f)*amount+5,5*s,17*std::sin(p-.45f)*amount-12};
            cloth(arm,elbow,9,9,shirt,.87f);cloth(elbow,hand,8,7,shirt,.76f);
            pad(hand+unit(hand-elbow)*4,10,13,7,hide,aligned(hand-elbow));
            V thigh=hip+V{0,10*s,0},knee=thigh+V{-37*amount,s*3,-34+amount*(21+8*std::cos(t*2)*s)};
            V foot=knee+V{-39*amount,0,-33+amount*(32+13*s*std::sin(t*2))};
            cloth(thigh,knee,11,12,pants,.84f);cloth(knee,foot,9,9,pants,.68f);
            pad(foot,26,12,12,boot,Axes::rotation(0,-.2f));
            if(travel>.1f){
                V wake={0,0,117.9f};
                for(int i=0;i<7;i++){
                    float k=std::fmod(c.visualTime*(c.swimFast?2.05f:1.4f)+i/7.f,1.f);
                    V v=wake+V{-175*k,s*(23+62*k),.41f*std::sin(k*47)};
                    m.bar(v,v+V{-9-12*k,s*6,0},3.3f-2*k,1.4f,0xabe1e4);
                }
            }
        }
        m.frame={};m.root={};
    }
