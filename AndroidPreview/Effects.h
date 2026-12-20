#pragma once
// Included in namespace Loft after the vertex batch definition.  Premultiplied
// translucent smoke and additive highlights share one depth-tested draw per layer.
constexpr const char* ParticleVS=R"GL(#version 300 es
layout(location=0) in vec3 p;
layout(location=1) in vec3 props;
layout(location=2) in vec3 tint;
layout(location=3) in float amount;
uniform vec3 eye,forward,right,up;
uniform vec2 lens;
out vec2 st;
flat out vec4 color;
flat out float style;
void main(){
 vec3 d=p-eye;
 float w=dot(d,forward);
 gl_Position=vec4(dot(d,right)*lens.x,dot(d,up)*lens.y,1.00012*w-6.00036,w);
 st=props.xy;style=props.z;color=vec4(tint,amount);
}
)GL";
constexpr const char* ParticleFS=R"GL(#version 300 es
precision highp float;
in vec2 st;
flat in vec4 color;
flat in float style;
out vec4 frag;
float h(vec2 p){
 vec3 a=fract(p.xyx*vec3(.1031,.11369,.13787));
 a+=dot(a,a.yzx+19.19);
 return fract((a.x+a.y)*a.z);
}
float n(vec2 p){
 vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
 return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+1.),f.x),f.y);
}
float fbm(vec2 p){return .52*n(p)+.28*n(2.13*p)+.14*n(4.61*p)+.06*n(p*9.7);}
void main(){
 float r=length(st),v=fract(style)*15.;
 if(r>=1.)discard;
 int k=int(style);
 float g=1.-smoothstep(.0,1.,r);
 if(k==0){
    frag=vec4(color.rgb*color.a*g*g,0.);
 }else if(k==1){
    // Turbulent, asymmetric plume with a bright central core and cool fringes.
    float a=atan(st.y,st.x);
    float q=fbm(st*6.7+v);
    float eddy=fbm(st*14.3-v-q);
    float radiance=.46+.14*sin(3.*a+v)+.135*cos(5.*a+q*5.)+.076*cos(a*8.+v);
    float extent=radiance*(.42+q)+.14*eddy;
    float deep=clamp((extent-r)*3.5+.13,0.,1.);
    float core=1.-smoothstep(.04,.325,r+.16*(q-.5));
    float noise=clamp(eddy*1.28+.4,.35,1.);
    vec3 flame=mix(vec3(1.,.195,.019),vec3(1.,.79,.17),deep*.82);
    flame=mix(flame,vec3(1.,.987,.77),core);
    float opacity=clamp(max(deep*noise,core)*color.a,0.,1.)*(1.-smoothstep(.71,1.,r));
    frag=vec4(flame*opacity*1.08,opacity*.85);
 }else if(k==2){
    vec2 u=st*2.45;
    float w=fbm(u+v);
    float t=fbm(u*1.73-vec2(v,w)*1.5+w*2.2);
    float density=g*(.19+1.18*smoothstep(.25,.78,w*.51+.49*t));
    float o=density*color.a;
    frag=vec4(color.rgb*(.7+.56*t)*o,o);
 }else{
    float g1=1.-smoothstep(0.,1.,abs(st.x));
    float g2=1.-smoothstep(.0,.76,abs(st.y));
    float power=color.a*g1*g2;
    frag=vec4(color.rgb*power*1.34,power*.29);
 }
}
)GL";

struct Particles{
    Batch batch;
    Axes camera;
    void quad(V center,V dx,V dy,float tag,V color,float opacity){
        if(opacity<.002f)return;
        auto pt=[&](float a,float b){batch.vertices.push_back({center+dx*a+dy*b,{a,b,tag},color,opacity});};
        pt(-1,-1);pt(1,-1);pt(1,1);
        pt(-1,-1);pt(1,1);pt(-1,1);
    }
    void disc(V p,float size,float angle,float tag,V tint,float k){
        float a=std::cos(angle)*size,b=std::sin(angle)*size;
        quad(p,camera.r*a+camera.u*b,camera.u*a-camera.r*b,tag,tint,k);
    }
    void streak(V p,V vel,float len,float w,float amount){
        V a=Scene::unitV(vel-camera.f*vel.dot(camera.f)),b=camera.f.cross(a);
        quad(p,a*len,b*w,3.1f,{1.f,.56f,.145f},amount);
        quad(p+a*(.29f*len),a*(len*.60f),b*(w*.53f),3.2f,{1,.94f,.65f},amount);
    }
    void impact(const Course& game,const ShotFX& e,float age){
        if(e.material<0 || age>.64f)return;
        bool metal=e.plate||e.material==12;
        const Axes plane=Scene::normalAxes(e.normal);
        V front=e.impact+e.normal*3;
        float k=game.cfg.vfx?1.f:.29f;
        if(e.material==27){
            for(int j=0;j<6;j++){
                float t=age+.005f,f=t/(.28f+e.rnd(j+37)*.3f);
                if(f>=1)continue;
                float a=Tau*e.rnd(j+88);
                V p=front+V{std::cos(a)*78*t,std::sin(a)*78*t,
                            t*(91+e.rnd(j)*145)-481*t*t};
                if(p.z>0)disc(p,8+23*f,a,2.15f,{.75f,.96f,1.f},k*(1-f));
            }
            return;
        }
        if(metal && age<.24f){
            float t=age+.012f;
            disc(front,45+t*112,.1f,.2f,{1.f,.58f,.17f},k*cap(1.f-t*9,0,1));
            for(int j=0;j<(game.cfg.quality==0?8:17);j++){
                float life=.056f+.169f*e.rnd(j+80);
                if(t>life)continue;
                float angle=Tau*e.rnd(j+15),speed=162+e.rnd(j+106)*473;
                V travel=plane.apply({std::sin(angle)*speed,std::cos(angle)*speed,68.f+e.rnd(j+52)*213.f});
                V p=front+travel*t-V{0,0,t*t*443};
                float f=1.f-t/life;
                streak(p,travel-V{0,0,900*t},1.5f+speed*.017f*f,2.53f*f+.41f,k*(f+.68f));
            }
        }
        // Plaster, brick, stone, wood and plate mist differ in opacity and hue.
        V tint=metal?V{.74f,.78f,.82f}:(e.material==2?V{.73f,.49f,.33f}:
               e.material==7?V{.66f,.47f,.27f}:V{.735f,.656f,.556f});
        for(int j=0;j<(metal?3:5);j++){
            float life=(metal?.31f:.61f)*(.69f+.31f*e.rnd(j+72));
            if(age>=life)continue;
            float f=age/life;
            float q=e.rnd(128+j)*Tau;
            V d=plane.apply({std::cos(q)*104,std::sin(q)*93,118+e.rnd(j+35)*47});
            V p=front+d*(age*(1-f*.63f))+V{0,0,f*f*19};
            disc(p,(metal?11.f:15.f)+std::sqrt(f)*(metal?29:54),q+f*.55f,
                 2.02f+.79f*e.rnd(142+j)+f*.033f,tint,(metal?.36f:.86f)*(1-f)*(1-f));
        }
    }
    void barrel(const Course& game,const ShotFX& e,float t){
        bool current=game.shots==e.serial && game.cfg.gear==e.gear;
        float heat=current?game.heat():0;
        float phase=e.rnd(58),aim=e.aim;
        bool small=e.gear==2;
        float scale=(small?.7f:e.gear==7?1.38f:e.gear==1?1.21f:1.f)*(1.f-.29f*aim);
        V muzzle=e.pose.muzzle,axis=e.pose.frame.f;
        if(heat>.005f){
            auto now=game.pose();
            V hot=now.muzzle+now.frame.f*(4.2f+t*64.f)+now.frame.u*(1.37f+aim*1.25f);
            float r=(9.8f+phase*3.4f+92*t)*scale;
            float rot=phase*Tau+t*7;
            disc(hot,r*2.42f,rot,.1f,{1.f,.42f,.092f},.46f*heat);
            disc(hot,r,rot,1.01f+.94f*phase,{1,1,1},heat);
            disc(hot,r*.45f,rot,.2f,{1,.93f,.61f},.99f*heat);
        }
        if(t<.12f && game.cfg.vfx){
            int n=game.cfg.quality==0?2:(small?3:6);
            for(int j=0;j<n;j++){
                float life=.038f+e.rnd(33+j)*.079f;
                if(t>=life)continue;
                float f=t/life;
                V d=e.pose.frame.apply({155+304*e.rnd(34+j),(e.rnd(61+j)-.5f)*305,
                                        (e.rnd(81+j)-.24f)*239});
                V p=muzzle+d*((t+.014f)*scale)-V{0,0,232*t*t};
                streak(p,d,(1.9f+e.rnd(44+j)*1.5f)*scale*(1-f),.36f*scale,(1-f)*.88f);
            }
        }
        if(t>.65f)return;
        // Wisps are released into the air, independent of subsequent aim.
        int levels=game.cfg.quality==0?2:4;
        for(int j=0;j<levels;j++){
            float start=.012f+j*.018f;
            float f=(t-start)/(.34f+e.rnd(44+j)*.22f);
            if(f<=0||f>=1)continue;
            float q=e.rnd(62+j)*Tau;
            V p=muzzle+axis*((2+j*1.17f+f*(33+15*std::sin(q)))*scale)+
                e.pose.frame.r*(scale*(std::cos(q)*f*15+std::sin(5*f+q)*2))+
                V{0,0,(4.f+f*19)*f*scale};
            float amount=std::min(1.f,f*13)*(1-f)*(1-f)*(.435f-aim*.234f);
            disc(p,(4.3f+19*f)*scale,q+f*.7f,2.03f+.75f*e.rnd(97+j)+.04f*f,{.76f,.79f,.828f},amount);
        }
    }
    void spray(const UI& g){
        if(!g.afloat()||g.swimPower<.05f)return;
        Axes heading=Axes::rotation(g.swimCourse);
        const float b=g.backAmount();
        V sea=g.pos;sea.z=.7f;
        for(int arm=0;arm<2;arm++){
            float age=g.dipAge[arm],s=arm?1.f:-1.f;
            if(age>.34f)continue;
            V point=sea+heading.apply({67+21*b,s*(2*b-1)*29.f,0})-g.velocity*age;
            float k=(1-age/.34f)*g.swimPower;
            disc(point,9+44*age,.1f,2.31f,{.89f,.99f,1},k*.83f);
            int n=g.cfg.quality==0?5:12;
            for(int i=0;i<n;i++){
                float a=2.4f*i+s,up=66+float(i*23%68)+44*b;
                V drop=point+V{std::cos(a)*56*age,std::sin(a)*76*age,age*(up-490*age)};
                if(drop.z>0)disc(drop,1.41f+.38f*(i%4)+age*6.f,a,2.61f,{.84f,.98f,1},k);
            }
        }
        if(b<.12f)return;
        for(int j=0;j<14;j++){
            float age=std::fmod(g.visualTime*3.22f+j*.073f,1.f);
            float s=j%2?-1:1;
            V tip=sea+heading.apply({-109-77*age,s*(9+24*age),age*(1-age)*(j%3==0?84:36)});
            disc(tip,4+7*age,j,2.23f,{.81f,.95f,1},b*(1-age)*.63f);
        }
    }
    void patrolFire(const UI& game){
        int actor=game.lastShooter;
        if(actor>=0&&game.crowd[actor].hp>0&&game.crowd[actor].flash>0){
            const auto& r=game.crowd[actor];
            RunRig pose(r);
            float k=cap(r.flash/.073f,0,1),spin=.86f*float(game.sent%13);
            V flame=pose.muzzle+pose.rifle.f*(4+5*k);
            disc(flame,28+16*k,spin,.1f,{1,.42f,.09f},k*.75f);
            disc(flame,13+13*k,spin,1.08f+.7f*k,{1,1,1},k);
            disc(flame,7+5*k,spin,.2f,{1,.94f,.66f},k);
        }
        for(const auto& p:game.incoming){
            if(!p.live&&p.fade<=0)continue;
            if(p.age<.23f){
                V smoke=p.origin+p.dir*(8+p.age*72)+V{0,0,46*p.age};
                disc(smoke,6+85*p.age,p.age*3,2.13f,{.81f,.79f,.76f},(.23f-p.age)*1.45f);
            }
            if(!p.live&&!p.hit&&p.material>=0){
                float age=.14f-p.fade;
                V spot=p.point()+p.normal*2;
                disc(spot,5+age*91,age,2.31f,{.83f,.8f,.75f},p.fade*3.8f);
                for(float s:{-1.f,1.f}){
                    V v=p.normal*128+camera.r*(s*118)+V{0,0,155+s*43};
                    streak(spot+v*age,v,4,.94f,p.fade*6);
                }
            }
            if(!p.live)continue;
            V point=p.point(),side=camera.f.cross(p.dir);
            float along=std::min(99.f,p.travelled*.49f);
            // Keep the luminous tip outside the near plane as a round passes.
            if(side.dot(side)<.0002f||along<1||(point-game.eye()).dot(camera.f)<44)continue;
            V segment=p.dir*along;
            side=Scene::unitV(side);
            quad(point-segment,segment,side*2.23f,3.1f,{1,.54f,.19f},.86f);
            quad(point-segment*.67f,segment*.67f,side*1.06f,3.1f,{1,.92f,.59f},.99f);
        }
    }
    void draw(const UI& game,GLuint program,bool foreground){
        if(game.screen==Inspect)return;
        batch.vertices.clear();camera=game.view();
        if(!foreground&&game.cfg.site>=2){patrolFire(game);spray(game);}
        if(game.screen==Flight&&batch.vertices.empty())return;
        for(auto& fx:game.events){
            if(!fx.serial)continue;
            float age=game.visualTime-fx.birth;
            if(age<0||age>.66f)continue;
            if(foreground)barrel(game,fx,age);else impact(game,fx,age);
        }
        if(batch.vertices.empty())return;
        batch.stream(false);
        glUseProgram(program);
        auto vector=[&](const char* key,V p){glUniform3f(glGetUniformLocation(program,key),p.x,p.y,p.z);};
        vector("eye",game.eye());vector("forward",camera.f);vector("right",camera.r);vector("up",camera.u);
        glUniform2f(glGetUniformLocation(program,"lens"),game.height/game.width/game.tanHalfVertical(),1/game.tanHalfVertical());
        glDepthMask(GL_FALSE);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        batch.render();
        glDepthMask(GL_TRUE);glDisable(GL_BLEND);
    }
};
