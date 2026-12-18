#pragma once
// The caller supplies GLES3 declarations (Android NDK or the headless test).
#include "RangeScene.h"
#include "RangeUI.h"
#include <map>
namespace Loft {
struct Vertex { V at,n,color;float glow; };
struct Pixel {float x,y,u,v,r,g,b,a;};
inline V rgb(uint32_t c) {return {float(c>>16)/255,float((c>>8)&255)/255,float(c&255)/255};}
struct Batch {
    std::vector<Vertex> vertices;
    GLuint vbo=0,vao=0;
    GLsizei count=0;
    void expand(const Solid& s){
        V color=rgb(s.tint&0xffffffu);
        V a=s.basis.f*(s.size.x*.5f),b=s.basis.r*(s.size.y*.5f),c=s.basis.u*(s.size.z*.5f);
        auto vert=[&](V p,V n){vertices.push_back({s.p+p,n,color,s.lit?1.f:float(s.tint>>24)});};
        auto quad=[&](V p,V q,V r,V t,V n){
            vert(p,n);vert(q,n);vert(r,n);vert(p,n);vert(r,n);vert(t,n);
        };
        if(s.oval){
            const int seg=(s.tint>>24)==8?8:14;
            const int rows=seg/2;
            auto point=[&](int i,int j){
                float t=Tau*j/seg,phi=Tau*(float(i)/rows-.5f)*.5f;
                float dx=std::cos(phi)*std::cos(t),dy=std::cos(phi)*std::sin(t),dz=std::sin(phi);
                V normal=Scene::unitV(s.basis.apply({dx/s.size.x,dy/s.size.y,dz/s.size.z}));
                vert(a*dx+b*dy+c*dz,normal);
            };
            for(int i=0;i<rows;i++)for(int j=0;j<seg;j++){
                point(i,j);point(i+1,j);point(i+1,j+1);
                point(i,j);point(i+1,j+1);point(i,j+1);
            }
        }else if(!s.cylinder){
            for(float d:{1.f,-1.f}){
                V p=a*d;quad(p-b-c,p+b-c,p+b+c,p-b+c,s.basis.f*d);
                p=b*d;quad(p-a-c,p+a-c,p+a+c,p-a+c,s.basis.r*d);
                p=c*d;quad(p-a-b,p+a-b,p+a+b,p-a+b,s.basis.u*d);
            }
        }else{
            int countSides=s.size.x>35?44:(s.size.x<10?9:14);V p=a;
            for(int j=1;j<=countSides;j++){
                float phi=j*Tau/countSides;
                V q=a*std::cos(phi)+b*std::sin(phi);
                V n=s.basis.f*std::cos(phi-Tau/(2*countSides))+s.basis.r*std::sin(phi-Tau/(2*countSides));
                quad(p-c,q-c,q+c,p+c,n);
                for(float d:{1.f,-1.f}){
                    V axis=s.basis.u*d;
                    vert(c*d,axis);vert(p+c*d,axis);vert(q+c*d,axis);
                }
                p=q;
            }
        }
    }
    void upload(const Scene& scene,bool fixed=false){
        vertices.clear();
        for(auto& s:scene.solids)expand(s);
        stream(fixed);
    }
    void stream(bool fixed){
        if(!vao){
            glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);
            glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
            for(int i=0;i<4;i++) {
                glEnableVertexAttribArray(i);
                glVertexAttribPointer(i,i==3?1:3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(const void*)(uintptr_t(i)*12));
            }
        }
        count=GLsizei(vertices.size());
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,count*sizeof(Vertex),vertices.data(),fixed?GL_STATIC_DRAW:GL_STREAM_DRAW);
        if(fixed)std::vector<Vertex>().swap(vertices);
    }
    void render(){glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,count);}
};
#include "Effects.h"
constexpr const char* WorldVS=R"GL(#version 300 es
layout(location=0) in vec3 at;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 col;
layout(location=3) in float surface;
uniform vec3 eye,forward,right,up;
uniform vec2 lens;
uniform int shadowPass;
out vec3 P,N,C;
out vec3 shadowPosition;
flat out int material;
void main() {
 vec3 d=at-eye;
 float w=dot(d,forward);
 vec3 L=normalize(vec3(-.79,-.91,1.26));
 vec3 T=normalize(cross(L,vec3(0,0,1)));
 vec3 R=cross(T,L);
 vec3 q=at-vec3(600,0,140);
 vec3 lightSpace=vec3(dot(q,T)/2440.,dot(q,R)/2440.,-dot(q,L)/4450.);
 gl_Position=shadowPass==1?vec4(lightSpace,1.):vec4(dot(d,right)*lens.x,dot(d,up)*lens.y,1.000429*w-6.0013,w);
 shadowPosition=.5*lightSpace+.5;
 P=at; N=normal; C=col; material=int(surface+.5);
 if(shadowPass==1 && material==14)gl_Position=vec4(2.,2.,2.,1.);
}
)GL";
constexpr const char* WorldFS=R"GL(#version 300 es
precision highp float;
precision highp int;
in vec3 P,N,C,shadowPosition;
flat in int material;
uniform vec3 eye,forward;
uniform int kind,quality,shadowPass;
uniform vec3 muzzle,flash;
uniform highp sampler2D sunDepth;
out vec4 frag;
float hash(vec2 p){
 vec3 a=fract(p.xyx*vec3(.1031,.11369,.13787));
 a+=dot(a,a.yzx+19.19);
 return fract((a.x+a.y)*a.z);
}
float noise(vec2 p){
 vec2 g=floor(p),f=fract(p);
 f=f*f*(3.-2.*f);
 return mix(mix(hash(g),hash(g+vec2(1,0)),f.x),mix(hash(g+vec2(0,1)),hash(g+1.),f.x),f.y);
}
float fbm(vec2 p){
 return noise(p)*.53+noise(p*2.12)*.29+noise(p*4.28)*.13+noise(p*9.32)*.05;
}
float shadow(float ndl){
 if(shadowPass!=0 || kind==2)return 1.;
 vec3 q=shadowPosition;
 if(any(greaterThan(abs(q.xy-.5),vec2(.499))))return 1.;
 vec2 coord=q.xy*2048.-.5,blend=fract(coord);
 vec2 t=(floor(coord)+.5)/2048.;
 float a=q.z-max(.00039,.00084*(1.-ndl));
 float v0=step(a,texture(sunDepth,t).r);
 if(quality==0)return v0;
 float v1=step(a,texture(sunDepth,t+vec2(1.,0.)/2048.).r);
 float v2=step(a,texture(sunDepth,t+vec2(0.,1.)/2048.).r);
 float v3=step(a,texture(sunDepth,t+vec2(1.)/2048.).r);
 return mix(mix(v0,v1,blend.x),mix(v2,v3,blend.x),blend.y);
}
vec3 atmosphere(vec3 dir){
 float y=max(.001,dir.z);
 vec3 sun=normalize(vec3(-.79,-.91,1.26));
 float highlight=pow(max(dot(dir,sun),0.),18.);
 vec3 result=mix(vec3(.91,.90,.819),vec3(.197,.452,.709),pow(smoothstep(-.04,.82,y),.54));
 float c=fbm(dir.xy/(y+.103)*1.04+vec2(.211,.319));
 float cloud=smoothstep(.51,.74,c)*.865*smoothstep(0.,.3,y);
 result=mix(result,vec3(1.,.979,.951)*(.93+.07*c),cloud);
 return result+vec3(.49,.40,.32)*highlight;
}
void main(){
 vec3 n=normalize(N), V=normalize(eye-P);
 vec2 uv=abs(n.z)>.71?P.xy:(abs(n.y)>.71?P.xz:P.yz);
 if(material==8){
   vec2 t=uv+vec2(P.z*.56,P.x*.39);
   if(noise(t*.137)+.58*noise(t*.036)<.441)discard;
 }
 if(shadowPass==1){frag=vec4(1.);return;}
 if(material==14){frag=vec4(atmosphere(-V),1.);return;}
 vec3 L=normalize(vec3(-.79,-.91,1.26));
 float nl=clamp(dot(n,L),0.,1.);
 float vis=shadow(nl);
 bool hand=kind==2;
 vec3 base=C;
 float shade=1.;
 float grain=hash(floor(uv*(hand?13.:1.21)));
 float grain2=noise(uv*(hand?.62:.078));
 float grain3=noise(uv*.017);
 float rim=pow(max(0.,1.-abs(dot(n,V))),3.6);
 float spec=0.;
 if(material==2 || material==5){
    bool wall=material==2;
    vec2 tileSize=wall?vec2(26.,8.65):vec2(76.,46.);
    vec2 grid=(uv+vec2(.27*(grain-.5)+.57*(grain2-.5)))/tileSize;
    grid.x+=.5*mod(floor(grid.y),2.);
    float variation=hash(floor(grid));
    vec2 sub=fract(grid);
    vec2 edge=min(sub,1.-sub)*tileSize;
    float joint=min(edge.x,edge.y);
    float width=wall?.55:.37;
    float blur=clamp(fwidth(joint)*.54,.14,1.05);
    float fill=smoothstep(width-blur,width+blur,joint);
    vec3 tint=wall?mix(vec3(.54,.49,.45),vec3(1.14,1.035,.99),variation):
      vec3(.887+variation*.139);
    vec3 mortar=wall?vec3(.68,.592,.489):vec3(.42,.39,.345);
    base=mix(mortar,base*tint,fill);
    if(wall) base.r+=fill*(hash(floor(grid)+1.)-.5)*.11;
    shade*=.86+.17*grain3+.09*(grain-.5)+.185*(grain2-.5);
    shade+=.15*(.5-sub.y)*exp(-max(0.,joint-width)*1.65)*fill;
    if(wall)shade*=.68+.32*smoothstep(2.,78.,P.z);
    else shade*=.77+.23*smoothstep(0.,140.,max(3.,min(898.-abs(P.y),1402.-P.x)));
 }else if(material==3 || material==10){
    float aging=noise(uv*.036+grain2*.066);
    shade=.88+.12*grain2+.115*(grain-.5)+.09*(aging-.48);
    if(material==3){
       float streak=noise(uv*vec2(.09,.007));
       float weather=1.-smoothstep(0.,87.,max(0.,P.z-320.));
       shade-=weather*streak*.152;
       shade-=.09*smoothstep(549.,633.,P.z);
       shade+=.06*grain3;
    }
 }else if(material==4){
    vec2 p=abs(n.x)>abs(n.y)?P.yx:P.xy;
    float u=fract(p.x/16.3);
    float v=fract(P.z/13.7);
    shade=.80+.14*cos(u*6.283)+.11*hash(floor(vec2(p.x/16.3,P.z/13.7)))+.06*(grain-.5);
    shade*=.74+.26*smoothstep(.01,.21,v);
    shade+=.17*pow(max(0.,cos(u*6.283+1.7)),5.);
    base.g+=.056*(grain3-.4);
 }else if(material==6){
    vec3 reflectRay=reflect(-V,n);
    float shimmer=noise(uv*.024)*.04;
    vec3 reflected=mix(vec3(.18,.24,.24),vec3(.57,.73,.84),smoothstep(-.15,.30,reflectRay.z+shimmer));
    float curtain=.1*cos(uv.x*.39)+.156*step(.5,noise(vec2(uv.x*.021,36.)));
    base=base*.44+reflected*(.33+rim*.44+curtain)+.045*vis;
 }else if(material==7||material==13||material==19){
    vec2 wood=hand?uv*vec2(.14,4.08):uv*vec2(.36,.024);
    float f=noise(wood*.51);
    float band=sin(wood.x*3.+wood.y+f*4.+noise(wood*.09)*8.);
    shade=.74+.29*f+.093*band+.069*grain;
    spec=hand?.16:.024;
 }else if(material==8){
    float m=noise(uv*.31);
    shade=(.62+.8*m+.40*(grain-.43))*(.8+.26*grain3);
    base+=vec3(.119,.12,.017)*smoothstep(.48,.86,m);
    nl=.25+.74*max(dot(L,n),0.);
 }else if(material==9){
    shade=.56+.68*grain+.21*grain2;
 }else if(material==11){
    shade=.61+.4*fract(P.z/7.);
 }else if(material==12 || (hand&&material==0)){
    float brushed=noise(uv*vec2(.43,5.67));
    shade=.85+.19*brushed+.12*(grain-.5);
    spec=.33;
 }else if(material==16||material==17||material==15){
    shade=.84+.18*grain2+.17*grain;
    if(material==16)shade*=.93+.07*sin(uv.y*28.)*sin(uv.x*31.);
    spec=material==17?.09:.04;
 }else shade=.955+.056*grain2;
 float up=clamp(.55+.45*n.z,0.,1.);
 vec3 skyLight=mix(vec3(.373,.359,.362),vec3(.807,.872,.935),up);
 vec3 sunlight=vec3(.67,.592,.488)*nl*vis;
 float ao=1.;
 if(!hand){
    if(P.z<6.){
       for(int i=0;i<5;i++){
          vec2 centre=vec2(930.+float((i+1)%3)*162.,float(i-2)*289.);
          vec2 d=(P.xy-centre)*vec2(.013,.014);
          ao*=1.-.47*max(0.,1.-dot(d,d));
       }
    }
    if(P.x>1130.&&P.x<1690.&&P.y< -510.&&P.y> -1108.&&P.z<278.)ao*=.89-.44*smoothstep(1130.,1520.,P.x);
    if(P.z>5.&&P.z<49.&&material!=8)ao*=.73+.27*smoothstep(0.,46.,P.z);
 }else{
    skyLight=vec3(.65,.70,.77)*(.70+.37*up);
    sunlight*=.81;
 }
 vec3 color=base*shade*(skyLight*ao+sunlight);
 vec3 H=normalize(V+L);
 float sheen=pow(max(dot(n,H),0.),hand?46.:26.);
 color+=spec*(sheen*vis*vec3(1.,.92,.82)+vec3(.28,.36,.43)*(rim+.36*max(n.z,0.)));
 if(material==20){
    color+=vec3(1.,.74,.27)*(.175*rim+.73*pow(max(dot(n,H),0.),15.)+.218*max(n.z,0.));
 }
 if(material==6)color=base*(.84+.18*vis);
 if(material==1)color=C*1.06;
 if(material==18)color=C*.58;
 if(!hand){
    color=mix(color,vec3(.792,.833,.858),smoothstep(420.,5220.,distance(eye,P))*.75);
 }else color+=vec3(.057,.066,.084)*rim;
 if(flash.x>.001){
    vec3 d=muzzle-P;
    float d2=max(dot(d,d),.05);
    vec3 lightDir=d*inversesqrt(d2);
    float hot=flash.x/(1.+d2/(hand?772.:3200.));
    float lit=.16+.84*max(dot(n,lightDir),0.);
    float edge=pow(max(0.,dot(n,normalize(V+lightDir))),12.);
    color+=vec3(1.,.435,.136)*hot*((.38+.8*base)*lit+.31*rim+1.07*edge);
 }
 float v=dot(-V,forward);
 color*=.858+.142*smoothstep(.42,.9,v);
 frag=vec4(color,1.);
}
)GL";
constexpr const char* FlatVS=R"GL(#version 300 es
layout(location=0) in vec2 p;
layout(location=1) in vec2 tex;
layout(location=2) in vec4 color;
uniform vec2 viewport;
out vec2 uv;
out vec4 tint;
void main(){
 gl_Position=vec4(p/viewport*vec2(2.,-2.)+vec2(-1.,1.),0.,1.);
 uv=tex;tint=color;
}
)GL";
constexpr const char* FlatFS=R"GL(#version 300 es
precision highp float;
uniform sampler2D atlas;
in vec2 uv;
in vec4 tint;
out vec4 frag;
void main(){frag=vec4(tint.rgb,tint.a*(uv.x<0.?1.:texture(atlas,uv).r));}
)GL";
struct Renderer {
    Particles particles;
    GLuint fxProgram=0;
    GLuint sunTex=0,sunFbo=0;
    GLuint world=0,flat=0,atlas=0,pixels=0,overlay=0;
    int sx=0,sy=0;
    std::string error;
    std::map<int,std::pair<int,float>> glyphs;
    Batch room,targets,weapon;
    Scene geometry;
    std::vector<Solid> staticWorld;
    std::vector<Pixel> hud;
    GLuint compile(GLenum stage,const char* source){
        GLuint h=glCreateShader(stage);glShaderSource(h,1,&source,nullptr);glCompileShader(h);
        GLint ok=0;glGetShaderiv(h,GL_COMPILE_STATUS,&ok);
        if(!ok){char buf[2048]={};glGetShaderInfoLog(h,sizeof buf,nullptr,buf);error+=buf;}
        return h;
    }
    GLuint program(const char* a,const char* b){
        GLuint h=glCreateProgram(),v=compile(GL_VERTEX_SHADER,a),f=compile(GL_FRAGMENT_SHADER,b);
        glAttachShader(h,v);glAttachShader(h,f);glLinkProgram(h);
        GLint ok=0;glGetProgramiv(h,GL_LINK_STATUS,&ok);
        if(!ok){char buf[2048]={};glGetProgramInfoLog(h,sizeof buf,nullptr,buf);error+=buf;}
        glDeleteShader(v);glDeleteShader(f);return h;
    }
    void init(const unsigned char* bytes,const int* ids,const float* advances,int count){
        world=program(WorldVS,WorldFS);flat=program(FlatVS,FlatFS);fxProgram=program(ParticleVS,ParticleFS);
        glGenTextures(1,&atlas);glBindTexture(GL_TEXTURE_2D,atlas);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D,0,GL_R8,1024,1024,0,GL_RED,GL_UNSIGNED_BYTE,bytes);
        for(int i=0;i<count;i++)glyphs[ids[i]]={i,advances[i]};
        glGenBuffers(1,&pixels);glGenVertexArrays(1,&overlay);
        glBindVertexArray(overlay);glBindBuffer(GL_ARRAY_BUFFER,pixels);
        for(int i=0;i<3;i++){
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,i==2?4:2,GL_FLOAT,GL_FALSE,sizeof(Pixel),(const void*)(uintptr_t(i)*8));
        }
        geometry.hall();room.upload(geometry,true);
        staticWorld=geometry.solids;
        // The buildings and trees do not move. Cache their light-space depth once.
        glGenFramebuffers(1,&sunFbo);glBindFramebuffer(GL_FRAMEBUFFER,sunFbo);
        glGenTextures(1,&sunTex);glBindTexture(GL_TEXTURE_2D,sunTex);
        glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,2048,2048,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,sunTex,0);
        GLenum empty=GL_NONE;glDrawBuffers(1,&empty);glReadBuffer(GL_NONE);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)error+="No depth texture";
        glBindTexture(GL_TEXTURE_2D,atlas);
        glViewport(0,0,2048,2048);glEnable(GL_DEPTH_TEST);glClear(GL_DEPTH_BUFFER_BIT);
        glUseProgram(world);glUniform1i(glGetUniformLocation(world,"shadowPass"),1);
        room.render();
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glUniform1i(glGetUniformLocation(world,"shadowPass"),0);
        glUniform1i(glGetUniformLocation(world,"sunDepth"),1);
        glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,sunTex);glActiveTexture(GL_TEXTURE0);
        hud.reserve(16384);
    }
    void size(int w,int h){sx=w;sy=h;glViewport(0,0,w,h);}
    // All HUD shapes and the UTF-8 glyph atlas share a single draw call.
    void paint(const Paint& o) {
        V color=rgb(o.rgb);
        auto vertex=[&](float x,float y,float u=-1,float v=-1){
            hud.push_back({x,y,u,v,color.x,color.y,color.z,o.alpha});
        };
        auto rect=[&](float x,float y,float w,float h,float u=-1,float v=-1,float len=0){
            vertex(x,y,u,v);vertex(x+w,y,u+len,v);vertex(x+w,y+h,u+len,v+len);
            vertex(x,y,u,v);vertex(x+w,y+h,u+len,v+len);vertex(x,y+h,u,v+len);
        };
        if(o.op==Panel)rect(o.x,o.y,o.w,o.h);
        else if(o.op==Stroke){
            float dx=o.w-o.x,dy=o.h-o.y,k=o.s*.5f/std::max(.001f,std::sqrt(dx*dx+dy*dy));
            float X=dy*k,Y=-dx*k;
            vertex(o.x-X,o.y-Y);vertex(o.x+X,o.y+Y);vertex(o.w+X,o.h+Y);
            vertex(o.x-X,o.y-Y);vertex(o.w+X,o.h+Y);vertex(o.w-X,o.h-Y);
        }else if(o.op==Ring){
            int n=std::min(96,std::max(20,int(o.w*1.5f)));
            float a=o.w-o.s*.5f,b=o.w+o.s*.5f,x=1,y=0;
            for(int i=1;i<=n;i++){
                float X=std::cos(Tau*i/n),Y=std::sin(Tau*i/n);
                vertex(o.x+a*x,o.y+a*y);vertex(o.x+b*x,o.y+b*y);vertex(o.x+b*X,o.y+b*Y);
                vertex(o.x+a*x,o.y+a*y);vertex(o.x+b*X,o.y+b*Y);vertex(o.x+a*X,o.y+a*Y);
                x=X;y=Y;
            }
        }else{
            float width=0,f=o.s/36.f;
            for(int pass=0;pass<2;pass++){
                float x=o.x-o.w*.5f*width;
                for(size_t j=0;j<o.text.size();){
                    int cp=(unsigned char)o.text[j++];
                    if(cp>=128){
                        int n=cp>=240?3:cp>=224?2:1;cp&=(1<<(6-n))-1;
                        while(n-- && j<o.text.size())cp=(cp<<6)|(o.text[j++]&63);
                    }
                    auto item=glyphs.find(cp);if(item==glyphs.end())continue;
                    int i=item->second.first;float dx=f*item->second.second;
                    if(pass==0)width+=dx;
                    else{
                        if(cp!=32)rect(x+dx*.5f-23*f,o.y-23*f,46*f,46*f,
                            ((i%21)*48.f+1)/1024,((i/21)*48.f+1)/1024,46.f/1024);
                        x+=dx;
                    }
                }
            }
        }
    }
    void render(const UI& ui){
        if(!world||!sx||!sy||!error.empty())return;
        geometry.targets(ui);targets.upload(geometry);
        geometry.handheld(ui);weapon.upload(geometry);
        glEnable(GL_DEPTH_TEST);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);
        glClearColor(.52f,.65f,.69f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glUseProgram(world);
        auto vec=[&](const char* s,V p){glUniform3f(glGetUniformLocation(world,s),p.x,p.y,p.z);};
        auto view=ui.view();vec("eye",ui.eye());vec("forward",view.f);vec("right",view.r);vec("up",view.u);
        glUniform2f(glGetUniformLocation(world,"lens"),float(sy)/sx/ui.tanHalfVertical(),1/ui.tanHalfVertical());
        glUniform1i(glGetUniformLocation(world,"quality"),ui.cfg.quality);
        const auto pose=ui.pose();
        vec("muzzle",pose.muzzle+pose.frame.f*4+pose.frame.u*2);
        vec("flash",{ui.heat(),0,0});
        int kind=glGetUniformLocation(world,"kind");
        glUniform1i(kind,0);room.render();glUniform1i(kind,1);targets.render();
        particles.draw(ui,fxProgram,false);
        glUseProgram(world);glClear(GL_DEPTH_BUFFER_BIT);glUniform1i(kind,2);weapon.render();
        particles.draw(ui,fxProgram,true);
        glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(flat);glUniform2f(glGetUniformLocation(flat,"viewport"),ui.width,ui.height);
        glBindTexture(GL_TEXTURE_2D,atlas);glBindVertexArray(overlay);glBindBuffer(GL_ARRAY_BUFFER,pixels);
        hud.clear();for(auto& cmd:ui.draw)paint(cmd);
        glBufferData(GL_ARRAY_BUFFER,hud.size()*sizeof(Pixel),hud.data(),GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES,0,GLsizei(hud.size()));
    }
};
} // namespace Loft
