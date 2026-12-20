#pragma once
#include "RangeCore.h"
#include <cstdio>
#include <string>
#include <vector>

namespace Loft {
using Color=uint32_t;
constexpr Color Cloud=0xf5f7ef, Mint=0x65f3da, Flame=0xff6356, Ink=0x0c1b25, Mist=0xb7ccd3, Slate=0x203442;
enum Op { Panel, Stroke, Ring, Label };
struct Paint {
    Op op;
    float x,y,w,h,s;
    Color rgb;
    float alpha;
    std::string text;
};
struct Hot {
    float x,y,w,h;int act;
    bool contains(float px,float py)const{return px>=x&&px<x+w&&py>=y&&py<y+h;}
};
inline std::string num(int n,int digits=1){
    char b[32];std::snprintf(b,sizeof b,"%0*d",digits,n);return b;
}
inline const char* modeName(int i){
    static const char* names[]={"固定靶","移动靶","反应靶","混合靶"};return names[i];
}
inline const char* controlName(int i) {
    static const char* names[]={"移动","发射","开镜","跳跃","蹲/滑","换弹","装备","快切","左开火","视角","角色","飞行"};return names[i];
}
enum Action {
    Resume=1,ChooseMode,ChooseGear,Setup,OpenEdit,ResetRun,EndRun,Back,Start,
    Less,More,LessADS,MoreADS,Normal,ToggleSound,ToggleFPS,Bigger,Smaller,Brighter,Fainter,Toggle,NextKey,
    ResetLayout,SaveLayout,FlipBar,PauseNow,ToggleFX,ShowPlayer,ShowReturn,ShowZoom,ShowNext,
    SkinA=-1,SkinB=-2,FlyStart=-3,FlyExit=-4,FlyBoost=-5,FlyOver=-6,FlyHUD=-7,StickLess=-8,StickMore=-9,Yard=-10,Studio=-11,Town=-12,Island=-13,SuitAt=-24,ModeAt=40,TimeAt=50,GearAt=60,QualityAt=70,RateAt=80,SlotAt=90
};
struct UI:Course {
    std::vector<Paint> draw;
    std::vector<Hot> taps;
    float width=1440,height=720,unit=1;
    int finger[32]={};
    float lastX[32]={},lastY[32]={};
    int selected=Pulse,chosenMode=Still,chosenTime=0,chosenSite=0,measured=0;
    bool bottom=false;
    Layout work[3];
    Layout draft;
    int draftSlot=0;
    Screen previous=Live;
    int preview=0;
    float gfxTime=0;
    int frames=0;
    void resize(int x,int y){
        if(x<=0||y<=0)return;
        unit=std::min(x/972.f,y/720.f);
        width=x/unit;height=y/unit;
    }
    void frame(float dt){
        gfxTime+=dt;frames++;
        if(gfxTime>=.65f){measured=int(frames/gfxTime+.5f);frames=0;gfxTime=0;}
        advance(dt);presentFX();compose();
    }
    void releaseAll(){
        for(int& id:finger)id=0;
        cancel();
    }
    void open(Screen target){
        releaseAll();screen=target;
        if(target==Sessions){chosenMode=mode;chosenTime=seconds;chosenSite=cfg.site;}
        if(target==Edit){draftSlot=cfg.slot;std::copy_n(cfg.layouts,3,work);draft=work[draftSlot];bottom=false;}
    }
    void background(){releaseAll();if(screen==Live)screen=Pause;}
    void back(){
        if(screen==Inspect||screen==Flight)open(Live);
        else if(screen==Live)open(Pause);
        else if(screen==Edit)open(Options);
        else if(screen==Results){open(Sessions);previous=Results;}
        else if(screen==Pause)open(Live);
        else open(previous);
    }
    void act(int a){
        sound(Select);
        if(a>=SuitAt&&a<SuitAt+OutfitCount){cfg.skinId=a-SuitAt;dirty=true;return;}
        if(a>=SlotAt){if(a-SlotAt!=draftSlot){work[draftSlot]=draft;draftSlot=a-SlotAt;draft=work[draftSlot];}return;}
        if(a>=RateAt){cfg.rate=a-RateAt;dirty=true;return;}
        if(a>=QualityAt){cfg.quality=a-QualityAt;dirty=true;return;}
        if(a>=GearAt){switchTo(a-GearAt);open(Live);return;}
        if(a>=TimeAt){chosenTime=(a-TimeAt)*30;return;}
        if(a>=ModeAt){chosenMode=a-ModeAt;return;}
        Button& b=draft.key[selected];
        switch(a){
            case Back:back();break;
            case PauseNow:open(Pause);break;
            case Resume:open(Live);break;
            case ChooseMode:previous=screen;open(Sessions);break;
            case ChooseGear:previous=screen;open(Loadout);break;
            case Setup:previous=screen;open(Options);break;
            case OpenEdit:open(Edit);break;
            case ResetRun:releaseAll();start(mode,seconds);break;
            case Yard:case Studio:case Town:case Island:chosenSite=a==Island?3:a==Town?2:int(a==Studio);break;
            case Start:releaseAll();
                if(chosenSite!=cfg.site){cfg.site=chosenSite;walls.clear();dirty=true;}
                start(chosenMode,chosenTime);break;
            case EndRun:releaseAll();finish();break;
            case Less:case More:cfg.sensitivity=std::max(20,std::min(200,cfg.sensitivity+(a==More?5:-5)));dirty=true;break;
            case LessADS:case MoreADS:cfg.ads=std::max(15,std::min(150,cfg.ads+(a==MoreADS?5:-5)));dirty=true;break;
            case SkinA:case SkinB:cfg.skinId=a==SkinB;dirty=true;break;
            case StickLess:case StickMore:cfg.joystick=std::max(50,std::min(210,cfg.joystick+(a==StickMore?5:-5)));dirty=true;break;
            case FlyStart:case FlyOver:releaseAll();launchFlight(a==FlyOver);break;
            case FlyExit:open(Live);break;
            case FlyBoost:flightSpeed=(flightSpeed+1)%3;break;
            case FlyHUD:releaseAll();cleanView=!cleanView;break;
            case Normal:cfg.sensitivity=100;cfg.ads=65;cfg.joystick=135;dirty=true;break;
            case ToggleSound:cfg.sound^=1;dirty=true;break;
            case ShowPlayer:orbit=2.43f;inspectHeight=0;inspectionZoom=0;open(Inspect);break;
            case ShowReturn:open(Live);break;
            case ShowZoom:inspectionZoom=1-inspectionZoom;break;
            case ShowNext:switchTo((cfg.gear+1)%equipmentCount);break;
            case ToggleFX:cfg.vfx^=1;dirty=true;break;
            case ToggleFPS:cfg.showFps^=1;dirty=true;break;
            case Bigger:case Smaller:b.scale=cap(b.scale+(a==Bigger?.1f:-.1f),.6f,1.6f);break;
            case Brighter:case Fainter:b.alpha=cap(b.alpha+(a==Brighter?.1f:-.1f),.2f,1);break;
            case Toggle:b.visible^=1;break;
            case NextKey:selected=(selected+1)%Controls;break;
            case FlipBar:bottom=!bottom;break;
            case ResetLayout:draft=Layout{};break;
            case SaveLayout:cfg.slot=draftSlot;work[draftSlot]=draft;std::copy_n(work,3,cfg.layouts);dirty=true;open(Live);break;
        }
    }
    void rect(float x,float y,float w,float h,Color c,float a=1){draw.push_back({Panel,x,y,w,h,0,c,a,{}});}
    void line(float x,float y,float X,float Y,float thick,Color c,float a=1){draw.push_back({Stroke,x,y,X,Y,thick,c,a,{}});}
    void ring(float x,float y,float r,float thick,Color c,float a=1){draw.push_back({Ring,x,y,r,0,thick,c,a,{}});}
    // Text is vertically centred. Alignment 0=left, 1=centre, 2=right.
    void text(float x,float y,float size,std::string t,Color c=Cloud,int align=1,float alpha=1){
        draw.push_back({Label,x,y,float(align),0,size,c,alpha,t});
    }
    void hot(float x,float y,float w,float h,int a){taps.push_back({x,y,w,h,a});}
    void tile(float x,float y,float w,float h,const std::string& t,int a,int state=0,float sz=21){
        Color bg=state==2?Flame:state==1?Mint:Slate;
        rect(x,y,w,h,bg,state?1:.96f);
        text(x+w/2,y+h/2,sz,t,state?Ink:Cloud);hot(x,y,w,h,a);
    }
    void row(float x,float y,float w,int n,const char* const* labels,int code,int chosen){
        for(int i=0;i<n;i++)tile(x+w*i/n,y,w/n-5,57,labels[i],code+i,i==chosen,20);
    }
    struct Area{float x,y,r;};
    Area area(int i) const {
        const Button& b=(screen==Edit?draft:cfg.layouts[cfg.slot]).key[i];
        float r=(i==Stick?84:i==Pulse?65:i==Arsenal?44:42)*b.scale;
        float pad=(i==Arsenal?2.35f:1.f)*r+17;
        float y=cap(b.y*height,r+10,height-r-10);
        float x=cap(b.x*width,pad,width-pad);
        if(y<92+r && (x<338+pad || x>width-288-pad))y=92+r;
        return {x,y,r};
    }
    bool down(int i)const{for(int k:finger)if(k==i+1)return true;return false;}
    void flightHUD(){
        if(cleanView)return;
        V offset=flightEye-base();
        const int dist=int(std::sqrt(offset.dot(offset))*.01f+.5f);
        rect(30,26,312,74,Ink,.89f);rect(30,26,5,74,Mint);
        text(52,49,22,"自由飞行   /   FREE CAM",Mint,0);
        text(52,79,17,"高度 "+num(int(std::round(flightEye.z*.01f)))+" m     距角色 "+num(dist)+" m",Cloud,0);
        const char* speeds[]={"速度  1X","速度  3X","速度  8X"};
        tile(width-571,26,138,60,speeds[flightSpeed],FlyBoost,0,20);
        tile(width-424,26,118,60,"俯瞰",FlyOver,0,20);
        tile(width-297,26,104,60,"隐藏",FlyHUD,0,20);
        tile(width-184,26,154,60,"返回角色",FlyExit,1,20);
        float x=.135f*width,y=.762f*height;
        ring(x,y,43,81,Ink,.32f);ring(x,y,84,2,Cloud,.74f);
        ring(x+right*51,y-forward*51,17,31,Mint,.86f);
        ring(x+right*51,y-forward*51,33,2,Cloud,.8f);
        for(int i=0;i<2;i++){
            float X=width-118,Y=height-262+144*i;
            bool held=down(i?Duck:Jump);
            ring(X,Y,31,58,Ink,.59f);ring(X,Y,62,2,held?Mint:Cloud,.91f);
            float sign=i?1.f:-1.f;
            for(int k:{-1,1})line(X,Y+sign*33,X+15*k,Y+sign*21,3,Mint);
            text(X,Y-sign*6,22,i?"下降":"上升",held?Mint:Cloud);
        }
        rect(width*.5f-258,height-72,516,43,Ink,.76f);
        text(width*.5f,height-50,18,"左摇杆移动   /   滑动转向   /   隐藏后轻触恢复",Cloud);
    }
    void flightStick(float x,float y){
        float dx=x-width*.135f,dy=height*.762f-y;
        float d=std::max(6720.f/cfg.joystick,std::sqrt(dx*dx+dy*dy));
        right=dx/d;forward=dy/d;
    }
    void flightTouch(int id,float x,float y){
        lastX[id]=x;lastY[id]=y;
        auto inside=[=](float X,float Y,float r){return (X-x)*(X-x)+(Y-y)*(Y-y)<=r*r;};
        int key=inside(width*.135f,height*.762f,109)?Stick:
            inside(width-118,height-262,71)?Jump:inside(width-118,height-118,71)?Duck:Controls;
        if(down(key))return;
        finger[id]=key+1;
        if(key==Stick)flightStick(x,y);
        vertical=float(down(Jump))-float(down(Duck));
    }
    bool dormant(int i)const{
        return screen==Live&&swimming&&(i==Pulse||i==LeftFire||i==Focus||i==Duck||i==Jump||i==Charge||i==Swap);
    }
    void touch(int id,int event,float px,float py,double stamp=-1){
        if(event==3){releaseAll();return;}
        if(id<0||id>=32)return;
        float x=px/unit,y=py/unit;
        if(event==0){
            compose();
            for(auto h:taps)if(h.contains(x,y)){act(h.act);return;}
            if(screen==Flight){
                if(cleanView)act(FlyHUD);else flightTouch(id,x,y);
                return;
            }
            if(screen==Inspect){finger[id]=Controls+2;lastX[id]=x;lastY[id]=y;return;}
            if(screen!=Live&&screen!=Edit)return;
            lastX[id]=x;lastY[id]=y;
            for(int i=Controls-1;i>=0;i--){
                if(dormant(i)||(screen==Live&&!cfg.layouts[cfg.slot].key[i].visible))continue;
                auto c=area(i);float dx=x-c.x,dy=y-c.y;
                if(i==Arsenal?(std::abs(dx)>2.35f*c.r||std::abs(dy)>c.r):
                   dx*dx+dy*dy>(c.r+8)*(c.r+8))continue;
                if(screen==Edit){finger[id]=i+1;selected=i;return;}
                if(down(i))return;
                finger[id]=i+1;
                switch(i){
                    case Stick:stickAt(x,y);break;
                    case LeftFire:case Pulse:firing=true;emitPulse();break;
                    case Focus:if(!swimming&&refill<=0)zoom=!zoom;break;
                    case Jump:jump();break;
                    case Duck:stanceTap(stamp);break;
                    case Charge:reload();break;
                    case Arsenal:act(ChooseGear);break;
                    case ChangeView:flipView();break;
                    case Showcase:act(ShowPlayer);break;
                    case Spectator:act(FlyStart);break;
                    case Swap:switchTo((cfg.gear+1)%equipmentCount);break;
                }
                return;
            }
            if(screen==Live && !down(Controls))finger[id]=Controls+1;
        } else if(event==1 && finger[id]){
            int i=finger[id]-1;
            float dx=x-lastX[id],dy=y-lastY[id];
            lastX[id]=x;lastY[id]=y;
            if(screen==Inspect){orbit=std::remainder(orbit-dx*.009f,Tau);inspectHeight=cap(inspectHeight+dy*.004f,-.47f,.32f);}
            else if(screen==Flight){
                if(i==Stick)flightStick(x,y);
                if(i==Controls)flyLook(dx,dy);
            }
            else if(screen==Edit && i<Controls){
                auto& b=draft.key[i];auto c=area(i);
                b.x=cap((c.x+dx)/width,0,1);b.y=cap((c.y+dy)/height,0,1);
            }else if(screen==Live){
                if(i==Stick)stickAt(x,y);
                if(i==Controls||i==Pulse)look(dx,dy);
            }
        } else if(event==2){
            if(finger[id]==Stick+1){right=forward=0;sprintStick=false;}
            int ended=finger[id]-1;finger[id]=0;
            if(screen==Flight)vertical=float(down(Jump))-float(down(Duck));
            if(ended==Pulse||ended==LeftFire)firing=down(LeftFire)||down(Pulse);
        }
    }
    void stickAt(float x,float y){
        auto c=area(Stick);float dx=x-c.x,dy=c.y-y;
        float radius=std::max(80.f*c.r/cfg.joystick,std::sqrt(dx*dx+dy*dy));
        float extent=std::sqrt(dx*dx+dy*dy);
        sprintStick=dy>c.r*(sprintStick?.61f:.84f)&&dy>extent*.56f;
        if(sprintStick)radius=extent;
        right=dx/radius;forward=dy/radius;
    }
    void icon(int i){
        bool editing=screen==Edit;
        auto b=(editing?draft:cfg.layouts[cfg.slot]).key[i];
        if(dormant(i)||(!b.visible&&!editing))return;
        auto c=area(i);float x=c.x,y=c.y,r=c.r;
        bool on=editing?selected==i:down(i)||(i==Focus&&zoom)||(i==Duck&&(duck||sliding()));
        float a=editing&&!b.visible?.35f:b.alpha;
        Color fg=on?Mint:Cloud;
        auto seg=[&](float X,float Y,float U,float W,float s=.067f){
            line(x+X*r,y+Y*r,x+U*r,y+W*r,s*r,fg,a);
        };
        if(i==Arsenal){
            float L=x-r*2.32f;
            rect(L,y-r*.76f,r*4.64f,r*1.52f,Ink,a*.9f);
            rect(L,y-r*.76f,4,r*1.52f,on?Mint:gun().accent,a);
            text(L+r*.31f,y-r*.13f,r*.54f,shortName(cfg.gear),fg,0,a);
            text(L+r*.32f,y+r*.39f,r*.296f,"切换装备",Mist,0,a);
            text(x+r*.82f,y,r*.77f,num(cells,2),fg,1,a);
            text(x+r*1.76f,y+r*.11f,r*.37f,"/ "+num(gun().cells),Mist,1,a);
            rect(L,y+r*.71f,4.64f*r*(refill>0?1-refill/gun().fill:float(cells)/gun().cells),r*.07f,gun().accent,a);
            return;
        }
        ring(x,y,r*.53f,r*.93f,Ink,(i==Stick?.28f:.44f)*a);
        ring(x,y,r,2.15f,fg,a*.76f);
        if(editing&&on)ring(x,y,r+5,3,Mint);
        if(editing){text(x,y,std::min(r*.53f,22.f),controlName(i),fg,1,a);return;}
        if(i==Stick){
            Color saved=fg;
            fg=(sprinting||swimFast)?Mint:Cloud;
            for(int j:{-1,1})for(float h:{-1.24f,-1.10f})seg(j*.14f,h+.09f,0,h,.045f);
            if(sprinting||sliding()||swimming){
                rect(x-35,y-r*1.5f-14,70,28,Ink,.82f);
                text(x,y-r*1.5f,18,swimming?(swimFast?"仰泳":"慢游"):sliding()?"滑铲":"疾跑",Mint);
            }
            fg=saved;
            for(int j=0;j<4;j++){
                float co=std::cos(j*Tau/4),si=std::sin(j*Tau/4);
                for(int d:{-1,1})seg(.84f*co,.84f*si,.73f*co+d*.08f*si,.73f*si-d*.08f*co,.034f);
            }
            ring(x+right*r*.61f,y-forward*r*.61f,r*.195f,r*.375f,fg,.62f*a);
            ring(x+right*r*.61f,y-forward*r*.61f,r*.38f,2,fg,a);
        }else if(i==Pulse||i==LeftFire||i==Focus){
            ring(x,y,r*(i!=Focus?.42f:.51f),.058f*r,fg,a);
            for(int d:{-1,1}){seg(d*.62f,0,d*.31f,0);seg(0,d*.62f,0,d*.31f);}
            if(i!=Focus)ring(x,y,.115f*r,.213f*r,on?Mint:0xffb189,a);
        }else if(i==Spectator){
            for(int d:{-1,1}){seg(0,.02f,d*.52f,-.39f);seg(d*.52f,-.39f,d*.14f,-.29f);}
            seg(0,0,0,-.55f);text(x,y+r*.42f,r*.4f,"飞行",fg);
        }else if(i==ChangeView||i==Showcase){
            if(i==ChangeView){
                text(x,y-r*.17f,r*.52f,cfg.third?"TPP":"FPP",Mint);
                text(x,y+r*.34f,r*.36f,"切换",fg);
            }else{
                ring(x,y-r*.31f,r*.207f,2.2f,fg,a);
                seg(-.35f,.1f,0,-.04f);seg(.35f,.1f,0,-.04f);
                text(x,y+r*.43f,r*.36f,"角色",fg);
            }
        }else if(i==Swap||i==Charge){
            for(int d:{-1,1}){
                seg(-.46f*d,-.21f*d,.48f*d,-.21f*d);
                seg(.48f*d,-.21f*d,.23f*d,-.46f*d);
                if(i==Charge)seg(-.46f*d,-.21f*d,-.46f*d,.02f*d);
            }
            if(i==Charge)text(x,y+.60f*r,.31f*r,"换弹",fg,1,a);
        }else if(i==Duck){
            ring(x+r*(sliding()?-.38f:.17f),y-r*.5f,r*.10f,.15f*r,fg,a);
            seg(sliding()?-.31f:.12f,-.34f,-.25f,.07f,.105f);
            seg(-.25f,.07f,.21f,sliding()?.13f:-.04f,.095f);
            seg(.21f,sliding()?.13f:-.04f,sliding()?.54f:.08f,.21f,.082f);
            seg(-.06f,-.23f,.33f,-.14f);
            text(x,y+r*.55f,r*.34f,sliding()?"滑铲":duck?"起身":"蹲 / 滑",fg,1,a);
        }else{
            float d=i==Jump?1.f:-1.f;
            seg(0,-d*.48f,0,d*.29f,.10f);
            for(int j:{-1,1})seg(0,-d*.5f,j*.34f,-d*.14f,.1f);
            seg(-.43f,.52f*d,.43f,.52f*d);
        }
    }
    #include "RangeReadout.inl"
    #include "RangeTideHUD.inl"
    const char* roundName()const{return cfg.site>=2?townMode(mode):modeName(mode);}
    void live(){
        if(scoped())sight();
        if(island())islandHUD();else if(cfg.site==2)townHUD();
        lifeBar();
        indicators();
        float x=width/2,y=height/2;
        rect(34,26,286,58,Ink,.80f);rect(34,26,4,58,Mint);
        text(57,55,22,roundName(),Cloud,0);
        text(160,55,23,num(score,4),Mint,0);
        text(301,55,18,shots?num(accuracy())+"%":"-- %",Cloud,2);
        hot(30,18,294,74,ChooseMode);
        if(width>=1220||!seconds){
            rect(328,26,178,58,Ink,.82f);rect(328,26,4,58,cfg.site?0xfec072:Mint);
            text(407,55,20,arenaName(cfg.site),Cloud);
            text(482,55,21,">",cfg.site?0xfec072:Mint);
            hot(328,18,179,74,ChooseMode);
        }
        if(cfg.showFps)text(44,104,16,num(measured)+" FPS",Mint,0);
        if(seconds){
            rect(x-65,26,130,54,Ink,.9f);
            text(x,53,25,"0"+num(remaining()/60)+" : "+num(remaining()%60,2),remaining()<10?Flame:Cloud);
            rect(x-65,80,130*remaining()/seconds,3,Mint);
        }
        const float X=width-283;
        for(int i=0;i<3;i++)rect(X+i*83,26,79,58,Ink,.77f);
        text(X+40,55,19,"模式");text(X+123,55,19,"设置");
        for(int i:{0,1})rect(X+195+13*i,44,6,22,Cloud);
        hot(X,18,83,74,ChooseMode);hot(X+83,18,83,74,Setup);hot(X+166,18,83,74,PauseNow);
        for(int i=0;i<Controls;i++)icon(i);
        if(swimming){
            float row=seconds||width<1340?116.f:55.f;
            rect(x-157,row-19,314,38,Ink,.78f);
            text(x,row,18,swimFast?"快速仰泳   /   轻推切换慢游":"轻推慢游   /   向前推到底仰泳",Mint);
            return;
        }
        if(scoped())return;
        if(zoom)ring(x,y,37,1.4f,Mint,.62f);
        for(int d:{-1,1}){
            float e=5+kick*152+spread()*height/(2*tanHalfVertical());
            line(x+d*e,y,x+d*(e+10),y,5,Ink,.85f);line(x,y+d*e,x,y+d*(e+10),5,Ink,.85f);
            line(x+d*e,y,x+d*(e+10),y,2.6f,Mint);line(x,y+d*e,x,y+d*(e+10),2.6f,Mint);
            if(hit>0)for(int j:{-1,1})line(x+d*12,y+j*12,x+d*21,y+j*21,3,bull?0xffda78:Cloud,hit/.18f);
        }
        rect(x-2,y-2,4,4,Cloud);
        if(hit>0&&cfg.site<2)text(x,y-55,21,bull?"靶心":"命中",bull?0xffe182:Cloud);
        if(streak>=2)text(x,y+61,18,num(streak)+" 连中",Mint);
        if(refill>0){
            rect(x-68,y+99,136,5,Ink);rect(x-68,y+99,136*(1-refill/gun().fill),5,Mint);
            text(x,y+121,16,"换弹中");
        }
        if(inside()&&!zoom&&!refill){
            auto h=building(pos,island(),12);
            HousePlan plan(*h);
            float level=pos.z-(island()?earth(h->x,h->y):0.f);
            bool stair=pos.y-h->y>plan.side;
            const char* hint=stair?"楼梯":level>300?"二楼   /   沿楼梯下楼":"一楼   /   画墙后方有楼梯";
            rect(x-117,height-147,234,35,Ink,.8f);
            text(x,height-129,16,hint,Mint);
        }else if(clock<4 && !zoom && !shots && !right && !forward && !duck && !sliding()){
            rect(x-223,height-147,446,40,Ink,.84f);
            text(x,height-127,18,island()?"右侧入海    轻推慢游    上推到底仰泳":"摇杆上推疾跑    单击蹲下    双击滑铲");
        }
    }
    void editor(){
        rect(0,0,width,height,Ink,.44f);
        for(float X=width/2;X<width;X+=64)for(int d:{-1,1})rect(width/2+(X-width/2)*d,0,1,height,Cloud,.11f);
        for(float y=height/2;y<height;y+=64)for(int d:{-1,1})rect(0,height/2+(y-height/2)*d,width,1,Cloud,.11f);
        for(int i=0;i<Controls;i++)icon(i);
        const auto& b=draft.key[selected];
        float x=width/2-462,y=bottom?height-176:16;
        rect(x-10,y,944,156,Ink,.98f);rect(x-10,y,944,3,Mint);
        text(x+8,y+40,23,"拖动按键",Cloud,0);
        for(int i=0;i<3;i++)tile(x+138+i*95,y+14,90,51,"布局 "+num(i+1),SlotAt+i,draftSlot==i,18);
        tile(x+441,y+14,114,51,bottom?"面板上移":"面板下移",FlipBar,0,18);
        tile(x+562,y+14,92,51,"重置",ResetLayout,0,18);
        tile(x+663,y+14,92,51,"取消",Back,0,18);tile(x+764,y+14,157,51,"保存并返回",SaveLayout,2,19);
        tile(x,y+82,147,57,std::string(controlName(selected))+"   >",NextKey,1,20);
        tile(x+156,y+82,106,57,b.visible?"隐藏":"显示",Toggle,0,19);
        for(int i=0;i<2;i++){
            float left=x+286+327*i;
            tile(left,y+82,60,57,"-",i?Fainter:Smaller);
            tile(left+248,y+82,60,57,"+",i?Brighter:Bigger);
            text(left+154,y+110,19,std::string(i?"透明度  ":"大小  ")+num(int((i?b.alpha:b.scale)*100+.5f))+"%");
        }
    }
    void menu(){
        float cx=width/2,cy=height/2,left=cx-428,y=cy-265;
        rect(0,0,width,height,Ink,.64f);
        rect(left-26,y-26,908,582,Ink,.97f);
        rect(left-26,y-26,908,4,Mint);
        const char* title=screen==Pause?"训练暂停":screen==Options?"操作与画面":screen==Sessions?"场景与模式":screen==Loadout?"切换装备":"本轮成绩";
        text(left,y+28,33,title,Cloud,0);
        text(left+245,y+31,16,preview?"TIDE ISLE   /   3.20   ·   320":"TIDE ISLE   /   3.20      AIMLAB",Mint,0);
        if(screen!=Results)tile(left+748,y+2,108,53,screen==Pause?"继续":"返回",Back,0,19);
        rect(left,y+78,856,1,Slate);
        if(screen==Options){
            const char* qal[]={"流畅","均衡","高画质"};
            const char* rates[]={"30","45","60","90","120","144"};
            text(left,y+116,22,"画质",Cloud,0);row(left+193,y+88,668,3,qal,QualityAt,cfg.quality);
            text(left,y+178,22,"帧率上限",Cloud,0);row(left+193,y+150,668,6,rates,RateAt,cfg.rate);
            for(int j=0;j<3;j++){
                float Y=y+213+j*56;
                int val=j==2?cfg.joystick:j?cfg.ads:cfg.sensitivity;
                text(left,Y+26,20,j==2?"移动摇杆灵敏度":j?"开镜灵敏度":"普通灵敏度",Cloud,0);
                tile(left+193,Y,85,50,"-",j==2?StickLess:j?LessADS:Less);
                rect(left+303,Y+23,339,5,Slate);
                float part=j==2?float(val-50)/160:j?float(val-15)/135:float(val-20)/180;
                rect(left+303,Y+23,339*part,5,Mint);
                rect(left+300+339*part,Y+16,7,19,Cloud);
                text(left+697,Y+26,21,num(val)+"%");
                tile(left+771,Y,85,50,"+",j==2?StickMore:j?MoreADS:More);
            }
            tile(left,y+384,269,53,cfg.sound?"音效   开":"音效   关",ToggleSound,cfg.sound,19);
            tile(left+283,y+384,269,53,cfg.showFps?"显示帧率   开":"显示帧率   关",ToggleFPS,cfg.showFps,19);
            tile(left+566,y+384,290,53,"重置灵敏度",Normal,0,19);
            tile(left,y+454,409,64,cfg.vfx?"开火特效   标准":"开火特效   柔和",ToggleFX,cfg.vfx,20);
            tile(left+434,y+454,422,64,"自定义触控布局",OpenEdit,2,22);
        }else if(screen==Sessions){
            const char* tips[]={"五个固定位置，命中后重新出现","五个圆靶沿各自轨道往返移动","单个圆靶随机亮起，限时 1.65 秒","交替排列固定靶和移动靶"};
            for(int i=0;i<Modes;i++)tile(left,y+104+i*104,238,89,chosenSite>=2?townMode(i):modeName(i),ModeAt+i,chosenMode==i,24);
            tile(left+280,y+104,185,69,"红瓦庭院",Yard,chosenSite==0,22);
            tile(left+475,y+104,185,69,"穹顶靶馆",Studio,chosenSite==1,22);
            tile(left+670,y+104,186,69,"松湾小镇",Town,chosenSite==2,22);
            tile(left+280,y+181,576,50,"潮汐岛   /   大型海岛      ·      游泳与探索",Island,chosenSite==3,20);
            text(left+280,y+323,17,chosenSite==3?"24 个人机   ·   16 栋双层房屋   ·   向右入海":chosenSite==2?"24 个人机   ·   100 HP   ·   可进屋上楼":tips[chosenMode],Cloud,0);
            const char* times[]={"不限时","30 秒","60 秒"};
            row(left+280,y+242,581,3,times,TimeAt,chosenTime/30);
            text(left+280,y+358,20,chosenTime?"个人最佳     "+num(cfg.high(chosenSite,chosenMode,chosenTime==60)):"暂停后可随时结算本轮成绩",Mint,0);
            tile(left+280,y+416,576,89,"开始新一轮",Start,2,24);
        }else if(screen==Loadout){
            equipmentMenu(left,y);
        }else if(screen==Pause){
            text(left,y+133,21,std::string(roundName())+"     /     "+(seconds?num(seconds)+" 秒":"不限时"),Mint,0);
            text(left,y+215,64,num(score,4),Cloud,0);
            text(left,y+285,21,num(hits)+" 次命中     "+num(accuracy())+"% 准确率",Mist,0);
            text(left,y+354,18,"双箭头快切装备，开镜键切换视野",Mist,0);
            text(left,y+390,18,"点下方装备栏可以选择其他型号",Mist,0);
            tile(left,y+440,424,74,"继续训练",Resume,2,24);
            const char* label[]={"切换模式","选择装备","操作与画面","重新开始","结束并结算"};
            const int cmd[]={ChooseMode,ChooseGear,Setup,ResetRun,EndRun};
            for(int i=0;i<5;i++)tile(left+472,y+105+i*84,384,72,label[i],cmd[i]);
        }else if(screen==Results){
            text(left,y+146,27,std::string(roundName())+"    /    "+num(int(clock))+" 秒",Mint,0);
            text(left,y+246,72,num(score,4),Cloud,0);
            text(left,y+326,21,record?"刷新个人最佳":seconds?"个人最佳    "+num(best()):"自由训练",Mint,0);
            std::string labels[]={"命中 / 发射","准确率",cfg.site>=2?"击倒":"靶心","最高连中",cfg.site>=2?"当前装备":mode==Reflex?"平均反应":"当前装备"};
            std::string vals[]={num(hits)+" / "+num(shots),num(accuracy())+"%",num(cfg.site>=2?knockouts:centers),num(longest),cfg.site<2&&mode==Reflex?(hits?num(int(latency*1000/hits))+" ms":"--"):gun().name};
            for(int i=0;i<5;i++){
                text(left+408,y+130+58*i,20,labels[i],Mist,0);
                text(left+852,y+130+58*i,23,vals[i],Cloud,2);
                rect(left+408,y+157+58*i,448,1,Slate);
            }
            tile(left,y+437,419,75,"更换模式",ChooseMode);
            tile(left+435,y+437,421,75,"再来一轮",ResetRun,2,24);
        }
    }
    void compose(){
        draw.clear();taps.clear();
        if(screen==Flight){flightHUD();return;}
        if(screen==Inspect){
            const auto& skin=outfit(cfg.skinId);
            rect(34,26,245,69,Ink,.91f);rect(34,26,5,69,skin.accent);
            text(55,60,22,"角色  /  "+num(skin.number,2)+"   "+skin.name,Cloud,0);
            for(int i=0;i<OutfitCount;i++){
                float top=115.f+66*i;
                const auto& entry=outfit(i);
                bool picked=cfg.skinId==i;
                rect(34,top,218,57,picked?entry.accent:Ink,picked?1:.88f);
                rect(46,top+11,10,35,entry.swatch);
                text(75,top+29,18,num(entry.number,2),picked?Ink:Mist,0);
                text(121,top+29,21,entry.name,picked?Ink:Cloud,0);
                if(picked){
                    line(204,top+29,211,top+36,3,Ink);
                    line(211,top+36,226,top+20,3,Ink);
                }
                hot(34,top,218,57,SuitAt+i);
            }
            tile(width-175,26,141,60,"返回训练",ShowReturn,1,21);
            tile(34,height-103,190,66,inspectionZoom?"查看全身":"查看细节",ShowZoom,0,21);
            tile(width-269,height-103,235,66,gun().name+std::string("    >"),ShowNext,0,20);
            rect(34,height-162,262,43,Ink,.8f);
            text(165,height-140,17,"拖动屏幕   360° 查看角色",Cloud);
        }else if(screen==Live)live();else if(screen==Edit)editor();else menu();
    }
};
} // namespace Loft
