            // Original long, sand-coloured silhouette with a dark telescopic
            // optic, transverse grip ribs and the selected outfit's enamel inlay.
            uint32_t sand=Steel|0xbc985f,bronze=Steel|0x886c44;
            uint32_t inlay=Steel|outfit(c.cfg.skinId).accent;
            bevel(-12,17,6.8f,7.6f,.3f,sand);bevel(16,42,7,7,1,bronze);
            barrel(39,tip-4,1.68f,1.1f,gunmetal);
            for(float s:{-1.f,1.f}){
                bar({-33,2.1f*s,-4},{-10,2.1f*s,-2},1.3f,1.4f,gunmetal);
                bar({-32,2.1f*s,1},{-10,2.1f*s,1},1.66f,1.7f,sand);
                bar({-27,2.1f*s,-4},{-17,2.1f*s,1},1.7f,1.6f,bronze);
                box({27,3.52f*s,1},{24,.38f,4.6f},sand);
                for(int i=0;i<8;i++){
                    box({17.7f+2.92f*i,3.76f*s,1.47f},{1.92f,.24f,2.45f},black,Axes::rotation(0,.33f));
                }
                box({4,3.44f*s,-1},{16,.21f,.35f},inlay);
                for(int i=0;i<5;i++)bolt(-9.2f+i*4.8f,3.56f*s,2.3f,.69f);
                bar({36,3.6f*s,-1},{52,4.41f*s,-2.21f},1.6f,1.47f,gunmetal);
                box({52,4.4f*s,-2.24f},{3.7f,2.4f,2.76f},black);
                for(int i=0;i<3;i++)box({72+i*2.f,2.6f*s,1.2f},{.94f,.68f,3.3f},black);
            }
            bevel(-35,-32,5.8f,13,-1.8f,grip);bevel(-30,-15,6,3,3.1f,black);
            bevel(70,tip,5.3f,5.5f,1.1f,iron);barrel(tip-.1f,tip+.2f,1.92f,1.1f,black);
            ridges(23,-10,3.46f,1.54f,4.53f);
            for(float q:{-4.f,11.f}){
                box({q,0,6.1f},{3.5f,4,4.1f},gunmetal);
                barrel(q-1.3f,q+1.3f,3.13f,9.36f,black);
            }
            barrel(-12,23,2.53f,9.36f,gunmetal);
            barrel(-13,-7,3.63f,9.36f,black);barrel(17,25,4.36f,9.36f,black);
            for(int j=0;j<6;j++)barrel(-12.86f+j*.77f,-12.41f+j*.77f,3.83f,9.36f,grip);
            barrel(22,22.69f,4.58f,9.36f,inlay);barrel(-13.3f,-13.f,3.37f,9.36f,iron);
            barrel(-13.43f,-13.3f,3.13f,9.36f,Visor|0x204956);
            barrel(25,25.15f,3.74f,9.36f,Visor|0x328688);
            tube({3,0,12.48f},4.6f,3.2f,black);tube({3,0,14.14f},4.41f,.46f,iron);
            tube({3,0,13.46f},4.72f,.24f,inlay);
            float cycle=c.screen==Inspect?0:std::sin(Tau*.5f*cap((1-c.wait/c.gun().interval-.07f)*1.6f,0,1));
            bar({-4-7*cycle,2.4f,1},{-4-7*cycle,7,-2+5*cycle},1.3f,1.4f,iron);
            oval({-4-7*cycle,7,-2+5*cycle},{3,3,3},black);
