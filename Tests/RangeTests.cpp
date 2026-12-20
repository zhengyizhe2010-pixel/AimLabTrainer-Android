#include "RangeUI.h"
#include "RangeScene.h"
#include <cassert>
#include <cstdio>
using namespace Loft;
int main(){
    Course c;
    c.emitPulse();assert(c.hits==1 && c.centers==1 && c.score==150 && !c.marks[2].visible);
    c.emitPulse();assert(c.shots==1);
    for(int i=0;i<50;i++)c.advance(.02f);
    assert(c.marks[2].visible && std::abs(c.pitch)<.0001f);
    c.right=1;c.forward=1;
    for(int i=0;i<35;i++)c.advance(.03f);
    assert(c.pos.x>210 && c.pos.y>210 && c.pos.x<310);
    for(int i=0;i<70;i++)c.advance(.1f);
    assert(c.pos.x==474 && c.pos.y==753);
    c.jump();c.advance(.2f);assert(c.lift>40);
    for(int i=0;i<5;i++)c.advance(.2f);
    assert(!c.lift);
    c.start(Reflex,30);c.emitPulse();assert(c.lit!=2);
    c.advance(.25f);assert(c.marks[c.lit].visible);
    for(int i=0;i<303;i++)c.advance(.1f);
    assert(c.screen==Results && c.record && c.best()==150 && c.missed>0);
    c.start(Strafe,60);assert(c.best()==0);float y=c.marks[0].p.y;
    c.advance(.2f);assert(c.marks[0].p.y!=y);
    c.start(Mixed,0);c.firing=true;
    for(int i=0;i<100;i++)c.advance(.05f);
    assert(c.shots>c.gun().cells);
    c.switchTo(2);c.advance(.25f);c.firing=true;c.emitPulse();
    int before=c.shots;for(int i=0;i<10;i++)c.advance(.05f);
    assert(c.shots==before);c.reload();assert(c.refill>0);
    c.screen=Pause;c.advance(.2f);assert(c.refill==c.gun().fill);
    Course copy;
    assert(copy.restore(&c.cfg,sizeof(c.cfg)) && copy.cfg.gear==2 && copy.cfg.best[Reflex][0]==150);
    c.cfg.layouts[2].key[1].alpha=NAN;
    assert(!copy.restore(&c.cfg,sizeof(c.cfg)) && !copy.restore(nullptr,0));
    UI ui;ui.resize(2400,1080);
    auto press=[&](int id,int key){ auto v=ui.area(key);ui.touch(id,0,v.x*ui.unit,v.y*ui.unit); };
    press(3,Stick);auto stick=ui.area(Stick);
    ui.touch(3,1,(stick.x+64)*ui.unit,stick.y*ui.unit);
    ui.touch(7,0,1400,550);ui.touch(7,1,1420,540);
    assert(ui.yaw>0 && ui.pitch>0 && !ui.shots);
    press(12,Pulse);ui.frame(.16f);
    assert(ui.firing && ui.shots==2 && ui.pos.y>0);
    ui.touch(7,2,0,0);assert(ui.firing);
    ui.touch(3,2,0,0);assert(!ui.right);
    ui.background();assert(ui.screen==Pause && !ui.firing);
    ui.act(Setup);ui.act(OpenEdit);ui.act(SlotAt+1);press(2,Pulse);
    auto trigger=ui.area(Pulse);ui.touch(2,1,(trigger.x-120)*ui.unit,trigger.y*ui.unit);
    ui.touch(2,2,0,0);ui.act(Smaller);ui.act(Fainter);ui.act(SaveLayout);
    assert(ui.cfg.valid() && ui.cfg.slot==1 && ui.area(Pulse).x<trigger.x-110 && ui.area(Pulse).r<trigger.r);
    for(int w:{1024,1280,1600,1900}){
        ui.resize(w,720);ui.compose();
        for(int i=0;i<Controls;i++){auto v=ui.area(i);assert(v.x>=v.r && v.x+v.r<=w && v.y+v.r<=720);}
        for(auto t:ui.taps)assert(t.x>=0 && t.x+t.w<=w);
        for(auto s:{Pause,Loadout,Options,Edit,Sessions,Results}){
            ui.open(s);ui.compose();assert(!ui.taps.empty());
            for(auto t:ui.taps)assert(t.x>=0 && t.x+t.w<=w && t.y>=0 && t.y+t.h<=720);
        }
        ui.open(Live);
    }
    // Reproduce the emulator exercise using the 1560 x 720 touch positions.
    UI android;android.resize(1560,720);
    auto tap=[&](int x,int y){android.touch(0,0,float(x),float(y));android.touch(0,2,0,0);};
    tap(1317,55);assert(android.screen==Sessions);
    tap(482,347);tap(921,365);tap(941,550);
    assert(android.screen==Live && android.mode==Strafe && android.seconds==30);
    float fromY=android.marks[1].p.y;
    android.advance(.25f);assert(android.marks[1].p.y!=fromY);
    android.touch(0,0,210,548);android.touch(0,1,374,548);android.advance(.25f);
    assert(android.pos.y>30);android.touch(0,2,0,0);
    tap(992,657);assert(android.screen==Loadout);
    tap(1100,358);assert(android.screen==Live && android.cfg.gear==2);
    float afterRight=android.pos.y;
    android.touch(0,0,210,548);android.touch(0,1,46,548);android.advance(.25f);
    assert(android.pos.y<afterRight);android.touch(0,2,0,0);
    Scene scene;scene.hall();assert(scene.solids.size()>750);
    int grass=0;
    for(const auto& part:scene.solids)if((part.tint&0xff000000u)==Lawn){
        ++grass;
        assert(part.p.x+.5f*part.size.x<=-762||part.p.x-.5f*part.size.x>=1678||
               std::abs(part.p.y)-.5f*part.size.y>=912);
    }
    assert(grass==8);
    Course proof;proof.cfg.third=0;
    proof.setWorld(scene.solids);
    assert(!proof.walls.empty() && !proof.spread());
    proof.emitPulse();
    assert(proof.hits==1 && proof.count==1 && proof.scars[0].target==2);
    Scene traces;
    traces.impressions(proof);
    assert(traces.solids.empty()&&traces.triangles.size()>=17*4*3);
    auto cutShape=traces.triangles;
    Scene detail;detail.impressions(proof,true);
    assert(detail.triangles.size()==6&&detail.triangles[0].tint>>24==22);
    assert((detail.triangles[2].tint&0xffff00u)==0xffff00u);
    traces.triangles.clear();
    for(int i=0;i<45;++i)proof.advance(.02f);
    traces.impressions(proof);
    assert(traces.triangles.size()==cutShape.size());
    float lo=1e3f,hi=0;int edges=0;
    for(size_t j=0;j<cutShape.size();j++){
        V diff=traces.triangles[j].p-cutShape[j].p;
        assert(diff.dot(diff)<.0001f);
        if(cutShape[j].tint==(Ash|0x181418)&&cutShape[j].n.x<-.9999f){
            V radius=cutShape[j].p-cutShape[0].p;float q=radius.dot(radius);
            if(q>.05f){lo=std::min(q,lo);hi=std::max(q,hi);++edges;}
        }
    }
    assert(edges>15&&hi>1.75f*lo);
    auto hitPosition=traces.triangles.front().p;
    proof.pos.y+=205;
    traces.triangles.clear();traces.impressions(proof);
    assert(traces.triangles.front().p.y==hitPosition.y);
    proof.marks[2].p.y+=40;
    traces.triangles.clear();traces.impressions(proof);
    assert(traces.triangles.front().p.y==hitPosition.y+40);
    proof.start(Still,0);
    proof.pitch=-.5f;proof.emitPulse();
    assert(!proof.hits && proof.count==1 && proof.scars[0].target==-1 && proof.scars[0].normal.z>.99f);
    auto floor=proof.scars[0].at;
    proof.right=1;proof.advance(.25f);proof.advance(.25f);
    assert(proof.pos.y>30 && proof.scars[0].at.y==floor.y);
    for(int i=0;i<90;++i)proof.stamp({float(i),0,0},{0,0,1},-1,5);
    assert(proof.count==80 && proof.scars[proof.cursor].at.x==10.f);
    proof.start(Still,0);
    assert(!proof.count && !proof.cursor && proof.pulseRay().x==1);
    proof.speed=1;
    float spread=proof.spread();bool left=false,right=false;
    for(int i=0;i<100;i++){
        V ray=proof.pulseRay();
        float z=ray.y*ray.y+ray.z*ray.z;
        assert(z>0 && z<=spread*spread);
        left|=ray.y<0;right|=ray.y>0;
    }
    assert(left && right);
    proof.focus=1;assert(proof.spread()<spread);
    proof.speed=0;assert(!proof.spread());
    proof.lift=65;assert(proof.spread()>0);
    UI settings;settings.resize(1560,720);
    auto leftKey=settings.area(LeftFire);
    settings.touch(8,0,leftKey.x,leftKey.y);
    assert(settings.firing && settings.shots==1);
    settings.touch(8,2,0,0);assert(!settings.firing);
    settings.act(Setup);settings.act(Less);settings.act(MoreADS);
    assert(settings.cfg.sensitivity==95 && settings.cfg.ads==70);
    settings.act(OpenEdit);settings.selected=LeftFire;
    for(int i=0;i<3;i++){
        settings.act(SlotAt+i);
        for(int n=0;n<=i;n++)settings.act(Smaller);
    }
    settings.act(SaveLayout);
    UI loaded;
    assert(loaded.restore(&settings.cfg,sizeof settings.cfg) && loaded.cfg.slot==2);
    for(int i=0;i<3;i++)
        assert(std::abs(loaded.cfg.layouts[i].key[LeftFire].scale-(.9f-i*.1f))<.0001f);
    assert(loaded.cfg.ads==70 && loaded.cfg.sensitivity==95);
    loaded.act(Normal);
    assert(loaded.cfg.ads==65 && loaded.cfg.sensitivity==100);
    loaded.look(100,0);float turn=loaded.yaw;loaded.focus=1;loaded.yaw=0;loaded.look(100,0);
    assert(std::abs(loaded.yaw-turn*.65f)<.00001f);
    UI fx;fx.resize(1560,720);fx.setWorld(scene.solids);
    assert(fx.heat()==0 && fx.cfg.vfx==1);
    fx.emitPulse();
    assert(fx.lastFX().plate && fx.heat()>.9f);
    auto initial=fx.lastFX();
    fx.frame(.13f);
    assert(fx.heat()>.90f);
    fx.yaw=.28f;fx.pos.y=100;fx.frame(.12f);
    assert(fx.lastFX().pose.muzzle.y==initial.pose.muzzle.y);
    assert(fx.lastFX().impact.y==initial.impact.y && fx.heat()==0);
    Scene items;items.handheld(fx);
    auto& brass=fx.shells[0];
    assert(fx.casingCursor==1&&brass.start.x==initial.pose.side.x);
    assert(brass.at(brass.first*.5f).z>brass.floor+12);
    assert(std::abs(brass.at(brass.first).z-brass.floor)<.005f);
    assert(brass.at(brass.first+.5f*brass.h1).z>brass.floor+2);
    assert(brass.at(brass.rest()+.7f).z==brass.floor);
    for(int j=0;j<6;j++)fx.advance(.23f);
    assert((fx.sounds&Tink)!=0&&brass.rang);
    fx.launchFlight();items.targets(fx);
    int pieces=0;
    for(auto& v:items.solids)if((v.tint>>24)==(Brass>>24))pieces++;
    assert(pieces>=2);fx.back();
    fx.act(ToggleFX);fx.start(Still,0);fx.pitch=-.48f;fx.emitPulse();
    assert(!fx.lastFX().plate && fx.lastFX().material>=0);
    assert(fx.heat()>0 && fx.heat()<.2f);
    assert(loaded.restore(&fx.cfg,sizeof fx.cfg) && loaded.cfg.vfx==0);
    fx.act(ToggleFX);fx.start(Still,0);fx.pitch=1.22f;fx.emitPulse();
    assert(fx.lastFX().material<0 && !fx.count && fx.heat()>0);
    fx.start(Still,0);
    for(auto& e:fx.events)assert(!e.serial);
    fx.firing=true;for(int i=0;i<240;i++)fx.frame(1.f/60);
    assert(fx.shots>fx.maxFX && fx.lastFX().serial==fx.shots);
    for(auto& e:fx.events)assert(e.serial>fx.shots-fx.maxFX);
    std::puts("Per-shot world transforms, brass, flash, impact materials, reduced effects and continuous fire passed");
    std::puts("Wall and moving target marks, spread, sensitivities, left fire and three saved layouts passed");
    std::printf("Courtyard: %zu static components\n",scene.solids.size());
    for(int i=0;i<3;i++){ui.switchTo(i);scene.handheld(ui);assert(scene.solids.size()>30);}
    scene.targets(ui);assert(scene.solids.size()>40);
    UI player;player.resize(1560,720);player.setWorld(proof.walls);
    assert(player.thirdPerson() && player.eye().x<0 && player.pose().side.x<60);
    auto button=[&](int index){
        auto key=player.area(index);
        player.touch(2,0,key.x,key.y);player.touch(2,2,0,0);
    };
    button(Pulse);assert(player.hits==1 && player.centers==1 && player.lastFX().plate);
    button(ChangeView);assert(!player.cfg.third && !player.thirdPerson());
    UI copyView;assert(copyView.restore(&player.cfg,sizeof player.cfg)&&!copyView.cfg.third);
    button(ChangeView);button(Focus);player.advance(.21f);
    assert(!player.thirdPerson()&&player.zoom);
    button(Focus);player.advance(.23f);assert(player.thirdPerson());
    button(Showcase);float spin=player.orbit;
    player.touch(8,0,845,428);player.touch(8,1,1370,470);player.touch(8,2,0,0);
    assert(player.screen==Inspect && player.orbit!=spin);
    int hitsBefore=player.shots;player.emitPulse();assert(player.shots==hitsBefore);
    player.act(ShowZoom);player.act(ShowNext);
    assert(player.cfg.gear==1 && player.inspectionZoom==1);
    player.back();assert(player.screen==Live);
    for(int i=0;i<46;i++){
        player.yaw=.23f*i;player.pitch=1.21f*std::sin(.31f*i);
        player.pos={-437.f,(i%2?753.f:-753.f),0};
        player.crouch=(i%2?.8f:0.f);player.lift=i%3?0.f:47.f;
        player.cfg.gear=i%3;player.walk=i*.2f;player.speed=.76f;
        auto view=player.view();
        assert(player.eye().z>0&&player.eye().x>-661&&std::abs(view.f.dot(view.r))<.0001f);
        scene.handheld(player);
        assert(scene.triangles.size()>10000&&scene.triangles.size()%3==0);
        for(auto& v:scene.triangles)assert(std::isfinite(v.n.dot(v.n))&&std::isfinite(v.p.dot(v.p)));
    }
    std::puts("First & third person, centered shot, scope return, outfit orbit and animated character mesh passed");
    UI aero;aero.resize(1560,720);aero.start(Strafe,30);aero.advance(.12f);
    auto touchAt=[&](int x,int y){aero.touch(1,0,x,y);aero.touch(1,2,x,y);};
    V eye=aero.eye();assert(eye.x<aero.pos.x&&eye.z>aero.head().z&&eye.y==aero.head().y);
    auto when=aero.clock;V oldPos=aero.pos;
    touchAt(257,177);assert(aero.screen==Flight&&aero.thirdPerson());
    touchAt(1060,55);assert(aero.flightSpeed==2);
    aero.touch(3,0,210,548);aero.touch(3,1,210,455);
    aero.touch(2,0,1442,458);
    aero.touch(4,0,731,311);aero.touch(4,1,873,246);
    assert(aero.vertical==1&&aero.forward>.99f&&aero.flightYaw>.3f&&aero.yaw==0);
    for(int j=0;j<23;j++)aero.advance(.2f);
    assert(aero.eye().x>5900&&aero.eye().z>5900&&aero.clock==when);
    aero.touch(3,2,0,0);aero.touch(2,2,0,0);aero.touch(4,2,0,0);
    assert(!aero.forward&&!aero.vertical&&!aero.right);
    touchAt(1197,54);assert(aero.screen==Flight&&aero.eye().z>1400&&aero.eye().x<0);
    auto high=aero.eye().z;
    aero.touch(2,0,1442,602);aero.advance(.2f);aero.touch(2,2,0,0);
    assert(aero.eye().z<high&&aero.clock==when);
    touchAt(1321,57);aero.compose();assert(aero.cleanView&&aero.draw.empty());
    touchAt(510,365);assert(!aero.cleanView);touchAt(1455,55);
    assert(aero.screen==Live&&aero.clock==when&&aero.shots==0&&aero.pos.x==oldPos.x&&aero.pos.y==oldPos.y);
    touchAt(1438,180);assert(aero.screen==Inspect);
    scene.handheld(aero);size_t night=scene.triangles.size();
    touchAt(120,231);assert(aero.cfg.skinId==1&&aero.dirty);
    scene.handheld(aero);assert(scene.triangles.size()>night);
    bool blue=false;for(auto v:scene.triangles)blue|=(v.tint==(Visor|0x13a1bc));
    assert(blue);aero.back();
    aero.act(Setup);touchAt(1155,446);assert(aero.cfg.joystick==140);aero.back();
    UI restored;assert(restored.restore(&aero.cfg,sizeof aero.cfg));
    assert(restored.cfg.skinId==1&&restored.cfg.joystick==140);
    restored.act(Normal);assert(restored.cfg.joystick==135);
    auto pad=restored.area(Stick);restored.stickAt(pad.x+50,pad.y);assert(restored.right>.99f);
    restored.look(100,0);assert(std::abs(restored.yaw-.357f)<.00002f);
    restored.cfg.third=0;
    for(int gear:{0,1,2}){
        restored.cfg.gear=gear;scene.handheld(restored);
        assert(scene.triangles.size()>10000);
        for(auto& v:scene.triangles)assert(std::isfinite(v.n.dot(v.n))&&std::isfinite(v.p.dot(v.p)));
    }
    Course rise,standard;rise.cfg.gear=1;
    for(auto* game:{&rise,&standard}){
        game->start(Still,0);game->firing=true;game->emitPulse();
        for(int i=0;i<6;i++)game->advance(.165f);
        game->firing=false;
    }
    assert(rise.pitch>.13f&&rise.pitch>3*standard.pitch&&rise.burst>=6);
    rise.look(0,rise.kick/(.00357f*.90f));assert(std::abs(rise.kick)<.0001f);
    for(int i=0;i<9;i++)rise.advance(.15f);
    assert(std::abs(rise.pitch)<.001f&&std::abs(rise.yaw)<.001f);
    std::puts("Flight beyond map, frozen timer, presets, skin persistence, gloves, joystick and AK camera compensation passed");
    UI twin;twin.resize(1560,720);twin.setWorld(scene.solids);
    auto hitUI=[&](int x,int y){
        twin.touch(2,0,float(x),float(y));twin.touch(2,2,float(x),float(y));
    };
    hitUI(405,50);assert(twin.screen==Sessions);
    hitUI(926,231);assert(twin.chosenSite==1&&twin.cfg.site==0);
    hitUI(925,365);hitUI(935,550);assert(twin.cfg.site==1&&twin.seconds==30&&twin.walls.empty());
    Scene indoor;indoor.hall(1);twin.setWorld(indoor.solids);
    assert(!twin.walls.empty()&&indoor.solids.size()>750);
    twin.emitPulse();assert(twin.hits==1&&twin.score==150);twin.finish();
    assert(twin.cfg.insideBest[Still][0]==150&&twin.cfg.best[Still][0]==0);
    twin.start(Still,0);hitUI(1438,180);assert(twin.screen==Inspect);
    for(int i=0;i<OutfitCount;i++){
        hitUI(130,144+i*66);assert(twin.cfg.skinId==i);
        for(int g=0;g<equipmentCount;g++){
            twin.cfg.gear=g;indoor.handheld(twin);
            bool colour=false;
            for(auto& v:indoor.triangles){
                colour|=(v.tint==(Visor|outfit(i).visor));assert(std::isfinite(v.p.dot(v.p)));
            }
            assert(colour);
        }
    }
    UI cold;assert(cold.restore(&twin.cfg,sizeof(twin.cfg))&&cold.cfg.site==1&&cold.cfg.skinId==5);
    auto bad=twin.cfg;bad.site=4;assert(!cold.restore(&bad,sizeof bad));
    bad=twin.cfg;bad.skinId=6;assert(!cold.restore(&bad,sizeof bad));
    twin.back();twin.act(FlyOver);assert(twin.eye().z<500&&twin.eye().z>300);twin.back();
    hitUI(1318,55);hitUI(724,230);hitUI(936,550);assert(twin.cfg.site==0&&twin.walls.empty());
    std::puts("Two scenes, isolated records, 6 outfits, 8 weapon views and save validation passed");
    // Keep the layout, selected outfit, scores and sound settings stored by 2.40.
    UI oldSave;oldSave.cfg.best[2][1]=1099;oldSave.cfg.insideBest[3][0]=435;
    oldSave.cfg.skinId=4;oldSave.cfg.layouts[1].key[Pulse].x=.55f;
    UI ported;assert(ported.restore(&oldSave.cfg,offsetof(Profile,townBest)));
    assert(ported.cfg.skinId==4&&ported.cfg.townBest[0][0]==0&&ported.dirty);
    assert(ported.cfg.best[2][1]==1099&&ported.cfg.insideBest[3][0]==435&&ported.cfg.layouts[1].key[Pulse].x==.55f);
    UI v;v.resize(1560,720);v.act(ChooseMode);v.act(Town);v.act(Start);
    Scene village;village.hall(2);v.setWorld(village.solids);
    assert(v.cfg.site==2&&village.solids.size()>3500);
    Scene wardrobeTest;
    v.act(ShowPlayer);wardrobeTest.targets(v);assert(wardrobeTest.triangles.empty()&&wardrobeTest.solids.empty());
    v.act(ShowReturn);wardrobeTest.targets(v);assert(!wardrobeTest.triangles.empty());
    for(const Runner& r:v.crowd)assert(r.hp==100&&passable(r.p,33));
    v.emitPulse();assert(v.hits==1&&v.receipts==1&&v.crowd[0].hp==48);
    assert(v.notices[0].region==HelmetZone&&v.notices[0].damage==52);
    v.pitch=v.kick=v.wait=0;v.emitPulse();
    assert(v.knockouts==1&&v.notices[1].hp==0&&v.notices[1].damage==48);
    V oldLocation=v.crowd[0].p;
    float frozenClock=v.clock;
    v.launchFlight();v.advance(.2f);assert(v.crowd[0].hp==0);
    for(int n=0;n<240;n++)v.advance(1.f/120);
    assert(v.crowd[0].hp==100&&(v.crowd[0].p-oldLocation).dot(v.crowd[0].p-oldLocation)>405*405);
    bool air[botCount]={},run[botCount]={};
    V from[botCount];
    for(int i=0;i<botCount;i++)from[i]=v.crowd[i].p;
    for(int n=0;n<720;n++){
        v.advance(1.f/60);
        for(int i=0;i<botCount;i++){
            auto& b=v.crowd[i];assert(passable(b.p,33)&&b.hp==100);
            if(b.z>25)air[i]=true;
            if((b.p-from[i]).dot(b.p-from[i])>129*129)run[i]=true;
        }
    }
    for(int i=0;i<botCount;i++)assert(air[i]&&run[i]);
    for(int g=0;g<equipmentCount;g++){
        UI game;game.resize(1560,720);game.cfg.site=2;game.cfg.gear=g;game.start(Mixed,30);
        for(int part=0;part<5;part++){
            game.tag(part,part,game.crowd[part].p);
            assert(game.crowd[part].hp==100-pointsFor(g,part));
        }
        game.finish();assert(game.best()>0&&!game.cfg.best[Mixed][0]&&!game.cfg.insideBest[Mixed][0]);
        UI copy;assert(copy.restore(&game.cfg,sizeof game.cfg));assert(copy.cfg.site==2&&copy.cfg.gear==g);
        game.cfg.site=0;
        for(int ring=0;ring<3;ring++){
            game.start(Still,0);game.cfg.third=0;game.yaw=std::atan2(23.f*ring,930.f);game.emitPulse();
            assert(game.hits==1&&game.notices[0].region==InnerRing+ring);
            assert(game.notices[0].damage==pointsFor(g,InnerRing+ring));
        }
    }
    assert(v.screen==Flight&&v.clock==frozenClock);v.back();
    assert(v.screen==Live&&v.clock==frozenClock);
    v.start(Still,0);v.cfg.third=0;v.setWorld({Solid{{280,0,150},{50,225,300},{},Brick,false,false}});
    v.emitPulse();assert(v.count==1&&v.scars[0].target==-1&&!v.hits&&v.crowd[0].hp==100);
    v.start(Still,0);v.forward=1;v.right=.3f;v.advance(.22f);
    auto oldPose=v.upperBody();auto oldChest=v.chest();v.advance(.2f);
    assert(std::abs(oldPose.f.y)<.00001f&&std::abs(v.upperBody().f.y)<.00001f);
    assert((oldChest-v.chest()).dot(oldChest-v.chest())>500);
    assert(std::abs(v.upperBody().r.z)<.028f);
    for(int j=0;j<48;j++){
        v.look(5,0);v.advance(.013f);
        assert(std::abs(v.upperBody().f.y)<1e-5f);
    }
    v.act(ChooseGear);
    for(int g=0;g<equipmentCount;g++){
        v.open(Loadout);v.touch(2,0,1112,249+46*g);v.touch(2,2,0,0);
        assert(v.screen==Live&&v.cfg.gear==g);
    }
    std::puts("Pine Bay 24 runners, five damage regions, three plate rings, respawn, cover, animation and 2.40 profile migration passed");
    UI action;action.resize(1560,720);action.cfg.site=2;action.start(Mixed,0);
    auto dashStick=action.area(Stick),key=action.area(Duck);
    auto stance=[&](double stamp){
        action.touch(3,0,key.x,key.y,stamp);action.touch(3,2,key.x,key.y,stamp+.045);
    };
    action.touch(1,0,dashStick.x,dashStick.y);
    action.touch(1,1,dashStick.x,dashStick.y-.67f*dashStick.r);
    action.advance(.24f);assert(!action.sprinting&&action.velocity.x>355);
    action.touch(1,1,dashStick.x,dashStick.y-dashStick.r);
    action.advance(.2f);assert(action.sprinting&&action.velocity.x>590);
    stance(4.00);action.advance(.11f);assert(action.duck&&!action.sprinting&&!action.sliding());
    stance(4.321);assert(!action.duck&&!action.sliding());
    stance(4.73);action.advance(.16f);stance(5.05);assert(action.sliding()&&!action.duck);
    float at=action.pos.x;
    action.advance(.18f);assert(action.head().z<94&&action.pos.x>at+116);
    action.touch(1,2,0,0);assert(!action.sprintStick);
    for(int i=0;i<6;i++)action.advance(.2f);
    assert(!action.sliding()&&action.slideMix<.01f&&action.head().z>161.f);
    action.pos={540,-787,0};action.yaw=-Tau*.25f;
    stance(6.7);stance(6.95);action.advance(.25f);
    assert(passable(action.pos)&&!action.sliding());
    action.start(Mixed,0);stance(7);action.act(FlyStart);action.back();stance(7.16);
    assert(!action.sliding());
    action.cfg.gear=5;action.start(Still,0);action.emitPulse();
    action.advance(.23f);assert(action.shots==3&&action.salvo==0&&action.cells==21);
    action.advance(.25f);action.advance(.04f);action.emitPulse();action.reload();action.advance(.2f);
    assert(action.shots==4&&action.salvo==0);
    action.start(Mixed,0);action.cells=2;action.emitPulse();action.advance(.24f);
    assert(action.shots==2&&action.salvo==0&&action.refill>0);
    action.start(Mixed,0);action.emitPulse();action.switchTo(6);
    action.advance(.25f);assert(action.shots==1&&action.cells==45&&action.gun().held);
    action.firing=true;action.advance(.24f);assert(action.shots==3);
    std::puts("Sprint, crouch, timestamped slide, wall collision, active flight, B3, L6 and jagged impacts passed");
    UI displayTest;displayTest.resize(1560,720);displayTest.act(Setup);
    displayTest.touch(0,0,1150,271);displayTest.touch(0,2,1150,271);
    assert(displayTest.cfg.rate==5&&fpsLimit(displayTest.cfg.rate)==144);
    UI savedRate;assert(savedRate.restore(&displayTest.cfg,sizeof displayTest.cfg)&&savedRate.cfg.rate==5);
    displayTest.cfg.rate=6;assert(!displayTest.cfg.valid());
    for(int g=0;g<equipmentCount;g++){
        UI re;re.cfg.gear=g;re.start(Mixed,0);re.cells=2;re.zoom=true;re.reload();
        assert(!re.zoom&&re.refill>0);
        float full=re.gun().fill;
        re.refill=.7f*full;
        auto old=re.exchange();assert(old.oldVisible&&old.oldShift.z<-.5f&&old.grip>.99f);
        re.refill=.5f*full;
        auto next=re.exchange();assert(next.newVisible&&next.newShift.z<-7&&next.oldShift.z<next.newShift.z);
        re.refill=.306f*full;assert(re.exchange().newShift.z>next.newShift.z);
        re.emitPulse();assert(!re.shots);
        for(int n=0;n<90;n++)re.advance(1.f/120);
        assert(!re.refill&&re.cells==re.gun().cells&&(re.sounds&Seat)&&!re.exchange().grip);
        re.cells--;re.reload();re.switchTo((g+1)%equipmentCount);
        assert(!re.refill&&!re.reloadProgress()&&re.cells==re.gun().cells);
    }
    std::puts("All eight animated reloads, two bounce phases, centred gait and 144Hz profile OK");
    #include "TideTests.inl"
    std::puts("Gameplay, profile, multitouch and menu tests passed");
}
