    // The long axis is hips -> crown. Roll around this axis so the head
    // stays at the leading end through the complete change of stroke.
    void swim(){
        const float t=c.stroke,b=c.backAmount(),power=c.swimPower;
        const float pi=Tau*.5f;
        Axes heading=Axes::rotation(c.swimCourse);
        m.frame=heading;m.root=origin;
        float angle=(1-b)*(1.32f-.96f*power)+b*.125f;
        V along{std::cos(angle),0,std::sin(angle)},down{along.z,0,-along.x},side{0,1,0},up{0,0,1};
        float bank=b*pi+.34f*std::sin(t+.14f)*power;
        auto rolled=[&](float a){return Axes{down*std::cos(a)+side*std::sin(a),
                     side*std::cos(a)-down*std::sin(a),along};};
        Axes chestFrame=rolled(bank),pelvis=rolled(b*pi+.13f*std::sin(t-.45f)*power);
        float wave=std::sin(2*t-.5f)*1.22f+std::sin(c.visualTime*2)*.69f;
        V shoulder{16*power+14*b,0,115.4f+wave+b*2.5f};
        V hip=shoulder-along*44;
        const auto paint=outfit(c.cfg.skinId).accent;
        // Keep local armour, belt and cloth seams attached to the torso.
        cloth(hip,shoulder,14.6f,17.5f,shirt,1.09f,.75f);
        m.frame=heading.local(chestFrame);m.root=origin+heading.apply(shoulder);
        armor({0,0,-14.5f});
        skin({},{},shirtFold,{{-6,10,14},{-3,12,14},{1,11,12},{6,8.1f,9}},.83f,.32f,14);
        m.frame=heading;m.root=origin;
        pad(hip,24,33,19,pants,pelvis);
        pad(hip+along*5,27,34,6,edge,pelvis);
        // Neck bends independently, keeping the visor above the moving water.
        V neck=shoulder+along*8+up*(3.47f+1.4f*b);
        float look=-.07f+(1.20f+.019f*std::cos(2*t))*b;
        Axes headFrame=Axes::rotation(pi*b,look,.044f*std::sin(t));
        m.root=origin+heading.apply(neck);m.frame=heading.local(headFrame);
        head({});
        m.root=origin;m.frame=heading;
        for(float s:{-1.f,1.f}){
            float p=t+(s>0?0:pi),w=std::sin(p),a=std::cos(p);
            V outward=chestFrame.r*s;
            V joint=shoulder+outward*20.35f;
            // Alternating straight-arm recoveries, bent underwater pulls,
            // and a small breast-high scull when treading water.
            float pull=std::max(0.f,-w),returning=std::max(0.f,w);
            V offset=along*(-a)+up*(w*(.76f+.24f*b))
                +outward*(.13f+.79f*pull+.17f*(1-b)*returning);
            V reach=unit(offset);
            V scull=unit(outward*.85f+V{.66f+.25f*a,0,-.37f+.13f*w});
            reach=unit(reach*power+scull*(1-power));
            float span=41+power*(18.9f-14.6f*pull-5.8f*returning*(1-b));
            V wrist=joint+reach*span;
            V pole=outward*(.96f+.42f*pull)+up*(.56f-1.73f*pull)-along*.17f;
            V elbow=bend(joint,wrist,pole,30.6f);
            V fore=unit(wrist-elbow);
            cloth(joint,elbow,9.1f,9.4f,shirt,.85f,.61f);
            cloth(elbow,wrist,7.6f,7.92f,shirtFold,.7f,.6f);
            cloth(joint, joint+unit(elbow-joint)*10,10.37f,10.3f,web,.92f,.14f);
            cloth(elbow-fore*2,elbow+fore*3,7.73f,8.64f,kneePad,.98f,.16f);
            m.rod(wrist-fore*7,wrist-fore*3,12.1f,carbon);
            m.rod(wrist-fore*5.4f,wrist-fore*4.2f,12.32f,paint);
            // Roll the hands with the shoulder and turn them on entry.
            V edgeDir=chestFrame.r+chestFrame.f*(.37f*s*a);
            V cross=unit(edgeDir-fore*edgeDir.dot(fore));
            if(cross.dot(cross)<.4f)cross=unit(fore.cross(along));
            V normal=fore.cross(cross);
            pad(wrist+fore*3.1f,10.9f,9.45f,5.56f,hide,{fore,cross,normal});
            for(int j=0;j<4;j++){
                V q=wrist+cross*((j-1.5f)*2.04f)+fore*6.32f;
                float l=j==0?4.6f:j==2?6.7f:5.9f;
                float curl=.7f+1.36f*pull;
                V tip=q+fore*l-normal*curl+cross*((j-1.5f)*.23f);
                if(c.cfg.rate<3)fingerPath(q,q+fore*(l*.4f),q+fore*(l*.74f)-normal*(curl*.35f),tip,cross,1.04f);
                else m.bar(q,tip,2.01f,2.33f,fingerPad);
            }
            m.bar(wrist+fore*2.2f-cross*(s*4),wrist+fore*7.7f-cross*(s*5.4f),2.64f,3.1f,hide);
            // Three opposed kick pairs over one full arm cycle.
            float phase=t*(2+b)+(s>0?0:pi);
            float kick=.27f*std::cos(phase)*power;
            V leg=hip+pelvis.r*(10.1f*s);
            V knee=leg+unit(along*(-1)+V{0,0,kick-.025f})*43;
            V shin=unit(along*(-1)+V{0,0,.43f*power*std::cos(phase-.79f)-.029f});
            V ankle=knee+shin*42.6f;
            cloth(leg,knee,11,11.1f,pants,.86f,.68f);
            cloth(knee,ankle,8.94f,9.24f,pants,.71f,.52f);
            m.oval(knee+pelvis.f*6.9f,{8.92f,15.4f,18.7f},kneePad,pelvis);
            m.rod(knee+shin*9,knee+shin*11,18.77f,edge);
            m.rod(ankle-shin*9,ankle,14.05f,boot);
            V toe=unit(shin+pelvis.f*.32f);
            Axes shoe={toe,unit(up.cross(toe)),{}};
            if(shoe.r.dot(shoe.r)<.2f)shoe.r=side;
            shoe.u=toe.cross(shoe.r);
            V sole=ankle+toe*7.8f-shoe.u*4.9f;
            skin(sole,shoe,boot,{{.1f,10,5.36f},{2,12.4f,6.41f},{6.2f,11.7f,6.21f},
                 {9,9.52f,5.65f,-2},{12,6.34f,5,-4},{13,.1f,.1f,-5}},.61f);
            pad(sole,25,13,3.5f,rubber,shoe);
            for(int j=-2;j<=2;j++)m.box(sole+toe*(j*4.7f)-shoe.u*1.68f,{2.47f,11.5f,1.09f},carbon,shoe);
        }
        m.frame={};m.root={};
    }
