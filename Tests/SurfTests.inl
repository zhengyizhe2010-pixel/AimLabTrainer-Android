        // Simulation produces one contact per hand, independent of render cap.
        int refArms=0,refKicks=0;
        for(int capId=0;capId<6;capId++){
            UI g;g.cfg.site=3;g.cfg.rate=capId;g.start(Still,0);
            g.pos={0,16200,-116};g.yaw=0;g.forward=1;g.sprintStick=true;
            int hz=fpsLimit(capId),enters=0,hands=0,kicks=0;
            unsigned last=0;
            for(int j=0;j<5*hz;j++){
                g.advance(1.f/hz);
                unsigned cue=g.drainSea();
                assert(cue&Course::InWater);
                if(cue&Course::EnterSea)enters++;
                if(cue&Course::Flutter)kicks++;
                unsigned contact=cue&(Course::HandA|Course::HandB);
                if(contact){
                    assert(contact!=last && contact!=(Course::HandA|Course::HandB));
                    last=contact;hands++;
                }
                assert((g.drainSea()&31)==0);
            }
            assert(enters==1 && hands>=8 && hands<=10 && kicks>=11 && kicks<=15);
            if(capId==0){refArms=hands;refKicks=kicks;}
            assert(std::abs(refArms-hands)<=1 && std::abs(refKicks-kicks)<=1);
            assert(g.swimFast && g.backAmount()>.999f && g.velocity.x>425);
            assert((g.drainSea()&(Course::Supine|Course::Gliding))==(Course::Supine|Course::Gliding));
            g.sprintStick=false;g.advance(.14f);
            assert(g.backAmount()<.95f && g.backAmount()>.45f);
            for(int j=0;j<hz;j++)g.advance(1.f/hz);
            assert(!g.swimFast && g.backAmount()==0 && g.velocity.x<214);
            assert((g.drainSea()&Course::Supine)==0);
            g.forward=0;g.advance(.24f);g.drainSea();
            for(int j=0;j<hz;j++){
                g.advance(1.f/hz);
                assert(g.drainSea()==Course::InWater);
            }
            g.screen=Pause;assert(g.drainSea()==0);g.screen=Live;
            g.cfg.sound=0;g.forward=1;g.advance(.2f);assert(g.drainSea()==0);
            g.cfg.sound=1;g.pos={0,12600,earth(0,12600)};
            g.advance(.025f);assert(g.drainSea()==Course::LeaveSea && g.drainSea()==0);
            assert(!g.swimming&&g.backAmount()==0);
        }
        std::printf("Surf: all 6 caps, roll, alternating hands, kicks, silence, pause and coast transitions passed\n");
