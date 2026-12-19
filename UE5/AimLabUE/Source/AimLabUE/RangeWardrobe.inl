    // Colour assignments follow clothing panels, not a global colour filter.
    struct Palette {uint32_t coat,fold,legs,strap,pack,seam,shell,hem,gloves;};
    void style(size_t firstPoint,size_t firstSolid){
        const int id=c.cfg.skinId;
        static constexpr Palette tones[OutfitCount]={
            {0x374e68,0x203047,0x2f4050,0x4a5765,0x354557,0x89909b,0x45596c,0x252c38,0x493f36},
            {0xd1b783,0x806342,0xad9368,0x807254,0x72664a,0xd4b889,0xd7ba88,0x584b38,0x987958},
            {0xd8e8f2,0x59738a,0x9fb7c8,0x809eb6,0xd1deea,0xf8fbfd,0xe5edf4,0x2e495f,0x6a88a0},
            {0xbd3836,0x541b27,0x332b38,0x402930,0x782331,0xff8050,0xda3b34,0x1f202a,0x483038},
            {0x477450,0x243c32,0x304138,0x827348,0x36583d,0xacc284,0x4b7452,0x1e2e29,0x605639},
            {0x644eaf,0x30295b,0x292745,0x544378,0x3c316b,0xbc90fc,0x8063d6,0x201f35,0x463667}
        };
        const auto& w=tones[id];
        const auto& look=outfit(id);
        auto dye=[&](uint32_t& col){
            switch(col){
                case shirt:col=Fabric|w.coat;break;
                case shirtFold:col=Fabric|w.fold;break;
                case pants:col=Fabric|w.legs;break;
                case web:col=Fabric|w.strap;break;
                case bag:col=Fabric|w.pack;break;
                case trim:col=Fabric|w.seam;break;
                case helmet:col=Fabric|w.shell;break;
                case edge:col=Fabric|w.hem;break;
                case hide:col=Leather|w.gloves;break;
                case welt:col=Fabric|w.seam;break;
                case fingerPad:col=Rubber|w.hem;break;
                case boot:col=Leather|w.gloves;break;
                case kneePad:col=Rubber|w.fold;break;
                case Visor|0xa86818:col=Visor|look.visor;break;
                case 0xf0a448:case 0xf4aa46:case 0xffbb54:case 0xdfb265:col=look.accent;break;
            }
        };
        for(size_t i=firstPoint;i<m.triangles.size();i++)dye(m.triangles[i].tint);
        for(size_t i=firstSolid;i<m.solids.size();i++)dye(m.solids[i].tint);
    }
    void headwear(){
        const int id=c.cfg.skinId;
        const auto accent=outfit(id).accent;
        // Face wrap with contoured side panels, trim and cheek seams.
        skin({1.8f,0,0},{},edge,{{.8f,7,6},{2.3f,10.8f,8.2f},{4.4f,11.74f,8.86f},
            {8.73f,11.76f,9.35f},{10.12f,10.2f,9.42f}},.8f,.08f,24);
        for(float s:{-1.f,1.f}){
            m.rod({13.85f,1.3f*s,2.65f},{11.7f,7.21f*s,7.82f},.51f,trim);
            m.rod({13.58f,2.25f*s,2.36f},{11.11f,7.87f*s,7.63f},.29f,carbon);
            m.rod({13.7f,1.8f*s,14.94f},{11.9f,s*7.8f,14.48f},.32f,accent);
            pad({-.87f,15.48f*s,11.6f},5.2f,.53f,1.21f,accent);
        }
        for(int j=0;j<3;j++)pad({14.14f,0,4.17f+1.37f*j},.58f,4.72f-.35f*j,.54f,metal);
        if(id==0){
            // Low twin optics above the visor.
            for(float s:{-1.f,1.f}){
                V q={12.55f,3.67f*s,21.54f};
                auto r=Axes::rotation(0,Tau/4-.16f);
                m.tube(q,5.31f,7.63f,carbon,r);
                m.tube(q+r.u*3.93f,4.55f,.72f,metal,r);
                m.tube(q+r.u*4.38f,3.52f,.38f,Visor|0x326d7f,r);
            }
        }else if(id==1){
            pad({11.54f,0,16.97f},12.83f,22.92f,1.58f,helmet,Axes::rotation(0,-.059f));
            pad({16.84f,0,16.49f},1.66f,20.93f,.56f,trim);
            m.rod({-13.36f,-9.4f,12.1f},{-17.6f,-11.7f,6},3.13f,web);
        }else if(id==2){
            skin({-2,0,0},{},shirt,{{5.47f,11.51f,12.7f,-3},{14.4f,13.8f,15.79f,-2},
              {18.3f,15.6f,15.82f,-.2f},{24,14.81f,14.13f,-.75f},{29,11.3f,11.1f,-1.46f},
              {31,6.48f,7.51f,-1.65f},{31.5f,.12f,.12f,-1.7f}},.93f,.64f,28);
            for(float s:{-1.f,1.f}){
                m.rod({8.43f,12.67f*s,16.5f},{6.68f,10.63f*s,25.7f},1.41f,accent);
                m.rod({6.68f,10.63f*s,25.7f},{-4,6.72f*s,30.54f},1.75f,web);
                pad({-12.75f,s*7.82f,21},5.14f,11.16f,6.03f,shirtFold,Axes::rotation(.43f*s));
            }
        }else if(id==3){
            for(float s:{-1.f,1.f}){
                for(int j=0;j<3;j++)
                    pad({-9.47f+5.53f*j,11.47f*s,21.85f},6.57f,4.46f,7.87f,helmet,Axes::rotation(-s*.13f,.16f));
                V q={10.7f,s*6.7f,5.14f};
                auto a=Axes::rotation(s*.6f,Tau/4+.19f);
                m.tube(q,6.74f,4.3f,carbon,a);m.tube(q+a.u*2.14f,5.2f,.55f,metal,a);
                m.tube(q+a.u*2.62f,3.76f,.58f,edge,a);
            }
            pad({-2,0,28.43f},15.1f,5.81f,2.82f,carbon);
            pad({-2,0,29.93f},13.8f,1.35f,.42f,accent);
        }else if(id==4){
            // Rolled brim and cloth tabs break up the outline of the hood.
            skin({-1,0,0},{},shirt,{{15.21f,14,13},{15.61f,19.3f,18.56f},{16.23f,20.41f,18.87f},
                  {16.86f,18,17.14f},{18.23f,13.3f,12.68f}},.95f,.94f,32);
            for(int j=0;j<11;j++){
                float a=(j-5)*.273f;
                pad({-14.71f*std::cos(a)-1.4f,14.85f*std::sin(a),11.f+(j%3)},2.98f,4.5f,10.8f+j%3,
                    j%2?bag:shirtFold,Axes::rotation(-a,.17f));
            }
        }else{
            for(float s:{-1.f,1.f}){
                pad({-4.8f,s*13.32f,23},7.52f,2.47f,17.8f,carbon,Axes::rotation(0,.4f));
                pad({-3.96f,s*14.65f,22.3f},2.22f,.69f,12,accent,Axes::rotation(0,.4f));
                m.rod({7.06f,s*9.48f,21},{-.7f,s*7.57f,26.87f},1.94f,accent);
                m.rod({-.7f,s*7.57f,26.87f},{-12.26f,s*6.18f,23.15f},1.7f,accent);
            }
            pad({-15.82f,0,17.44f},1.46f,18.58f,2.14f,accent);
        }
    }
    void tailoring(V shoulders,V waist){
        const int id=c.cfg.skinId;
        const auto a=outfit(id).accent;
        V chest=shoulders+V{15,0,-4.25f};
        for(float s:{-1.f,1.f}){
            // Overlapping shoulder shells with bound edges, seals and a unit stripe.
            V p=shoulders+V{-s*2.35f,s*20.75f,1.2f};
            Axes angle=Axes::rotation(-s*.15f,.06f,-s*.17f);
            pad(p,19.51f,15.75f,12.8f,edge,angle);
            pad(p+V{.64f,1.23f*s,2.17f},19.56f,14.7f,10.77f,id==2?shirt:helmet,angle);
            pad(p+V{.32f,5.78f*s,3.84f},13.25f,4.52f,6.7f,web,angle);
            m.rod(p+V{-7.6f,8.56f*s,2.12f},p+V{6.24f,8.48f*s,2.41f},.93f,a);
            for(int j=0;j<3;j++){
                V q=chest+V{2.72f,(2.37f+j*2.65f)*s,.38f};
                m.rod(q,q+V{0,-1.12f*s,-2.37f},.66f,a);
            }
            if(id==2||id==3||id==5){
                pad(p+V{-.9f,3.94f*s,4.67f},20.1f,12.7f,8.21f,helmet,angle);
                pad(p+V{1.31f,6.62f*s,6.26f},13.6f,8.4f,3.92f,shirtFold,angle);
                pad(p+V{1.57f,7.54f*s,7.9f},9.71f,5.16f,.98f,a,angle);
            }
            V q=waist+V{1,18.55f*s,1.8f};
            pad(q,12.74f,5.95f,8.63f,shirtFold);
            pad(q+V{.82f,2.97f*s,0},9.78f,1.8f,5.14f,web);
            m.rod(q+V{-3.61f,3.93f*s,.4f},q+V{2.73f,3.93f*s,.4f},.85f,a);
        }
        V rear=shoulders+V{-23.71f,0,-21.1f};
        for(float s:{-1.f,1.f}){
            m.rod(rear+V{0,5.82f*s,1.65f},rear+V{0,0,-2.1f},.95f,a);
            m.rod(rear+V{0,5.82f*s,4.21f},rear+V{0,0,.46f},.95f,trim);
        }
        if(id==4){
            for(int j=-4;j<=4;j++){
                float k=j*4.18f;
                V o=shoulders+V{-6.35f,k,5.23f-std::abs(k)*.19f};
                cloth(o,o+V{-9,k*.33f,-12.f+(j%3)},3.82f,3.83f,j%2?shirt:bag,.71f,.41f);
            }
        }
    }
