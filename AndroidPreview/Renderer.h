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
    // Reuse unit circles across the thousands of curved parts in a frame.
    struct Circles {
        V rim[45][45],mid[45][45];
        Circles(){
            for(int n:{9,14,44})for(int j=0;j<=n;j++){
                const float a=Tau*j/n,b=a-Tau/(2*n);
                rim[n][j]={std::cos(a),std::sin(a),0};
                mid[n][j]={std::cos(b),std::sin(b),0};
            }
        }
    };
    void expand(const Solid& s){
        V color=rgb(s.tint&0xffffffu);
        V a=s.basis.f*(s.size.x*.5f),b=s.basis.r*(s.size.y*.5f),c=s.basis.u*(s.size.z*.5f);
        auto vert=[&](V p,V n){vertices.push_back({s.p+p,n,color,s.lit?1.f:float(s.tint>>24)});};
        auto quad=[&](V p,V q,V r,V t,V n){
            vert(p,n);vert(q,n);vert(r,n);vert(p,n);vert(r,n);vert(t,n);
        };
        if((s.tint>>24)==8){
            // Crossed sprays of photographed leaves on the surface of each crown.
            uint32_t seed=uint32_t(1531+int(std::abs(s.p.y)*317+std::abs(s.p.x)*1127));
            auto rnd=[&](){seed=seed*1664525u+1013904223u;return float(seed>>8)/16777216.f;};
            bool large=s.size.x>130;
            int total=large?19:(s.size.x<28?7:13);
            for(int j=0;j<total;j++){
                float angle=j*2.399963f+rnd()*.37f;
                float z=(j+.5f)*2.f/total-1.f,r=std::sqrt(1-z*z);
                V dir{r*std::cos(angle),r*std::sin(angle),z};
                V n=s.basis.apply(dir);
                V center=s.p+(a*dir.x+b*dir.y+c*dir.z)*(.51f+.43f*rnd());
                float size=(.46f+.38f*rnd())*std::min(s.size.x,s.size.z)*(large?.94f:1.12f);
                V axis=Scene::unitV(n+V{.16f-rnd()*.32f,.14f-rnd()*.28f,.68f})*(size*.51f);
                V side=Scene::unitV(axis.cross({rnd()-.5f,rnd()-.5f,rnd()-.52f}))*(size*.36f);
                float light=(.87f+.48f*color.y+.49f*rnd())*(.85f+.22f*n.z);
                auto leaf=[&](float x,float y){
                    vertices.push_back({center+axis*y+side*x,Scene::unitV(n+V{0,0,.62f}),
                        {.237f+.229f*x,.497f+.493f*y,light},8.f});
                };
                leaf(-1,-1);leaf(1,-1);leaf(1,1);leaf(-1,-1);leaf(1,1);leaf(-1,1);
            }
            return;
        }
        if(s.oval){
            constexpr int seg=14,rows=seg/2;
            static const Circles rings;
            Vertex mesh[rows+1][seg];
            for(int i=0;i<=rows;i++){
                float phi=Tau*(float(i)/rows-.5f)*.5f,co=std::cos(phi),dz=std::sin(phi);
                for(int j=0;j<seg;j++){
                    V xy=rings.rim[seg][j]*co;
                    V normal=Scene::unitV(s.basis.apply({xy.x/s.size.x,xy.y/s.size.y,dz/s.size.z}));
                    mesh[i][j]={s.p+a*xy.x+b*xy.y+c*dz,normal,color,s.lit?1.f:float(s.tint>>24)};
                }
            }
            auto point=[&](int i,int j){vertices.push_back(mesh[i][j%seg]);};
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
                static const Circles rings;
                V t=rings.rim[countSides][j],m=rings.mid[countSides][j];
                V q=a*t.x+b*t.y;
                V n=s.basis.f*m.x+s.basis.r*m.y;
                quad(p-c,q-c,q+c,p+c,n);
                for(float d:{1.f,-1.f}){
                    V axis=s.basis.u*d;
                    vert(c*d,axis);vert(p+c*d,axis);vert(q+c*d,axis);
                }
                p=q;
            }
        }
    }
    struct Chunk {V center;float radius;int start,count;bool sea;};
    std::vector<Chunk> chunks;
    void bakeChunks(const Scene& scene){
        // Local batches stay in a single VBO. Vectors are released once the
        // buffer is uploaded. Large surfaces and horizon use their own range.
        using Cell=std::pair<int,int>;
        std::map<Cell,std::vector<const Solid*>> groups;
        auto key=[](V p){return Cell{int(std::floor(p.x/1850)),int(std::floor(p.y/1850))};};
        for(auto& s:scene.solids){
            bool wide=(s.tint>>24)==14||s.size.x>2300||s.size.y>2300;
            groups[wide?Cell{100,100}:key(s.p)].push_back(&s);
        }
        std::map<Cell,std::vector<int>> refs;
        for(int i=0;i<int(scene.triangles.size());i+=3){
            auto& t=scene.triangles[i];
            Cell cell=(t.tint>>24)==27&&(std::abs(t.p.x)>=19000||std::abs(t.p.y)>=19000)?
                Cell{100,100}:key(t.p);
            // A distinct cell range lets the swimmer draw below the surface.
            // The static VBO, cell culling and shadow pass are still shared.
            if((t.tint>>24)==27)cell.first+=256;
            refs[cell].push_back(i);groups[cell];
        }
        for(auto& pair:groups){
            size_t at=vertices.size();
            for(auto s:pair.second)expand(*s);
            auto ref=refs.find(pair.first);
            if(ref!=refs.end())for(int i:ref->second)for(int j=i;j<i+3;j++){
                auto& t=scene.triangles[j];vertices.push_back({t.p,t.n,rgb(t.tint&0xffffff),float(t.tint>>24)});
            }
            if(at==vertices.size())continue;
            V min{1.e6f,1.e6f,1.e6f},max=min*(-1);
            for(size_t j=at;j<vertices.size();j++){
                auto q=vertices[j].at;
                min={std::min(q.x,min.x),std::min(q.y,min.y),std::min(q.z,min.z)};
                max={std::max(q.x,max.x),std::max(q.y,max.y),std::max(q.z,max.z)};
            }
            V d=max-min;
            bool sea=pair.first.first>=128;
            bool horizon=pair.first.first==(sea?356:100);
            chunks.push_back({(min+max)*.5f,horizon?1e6f:std::sqrt(d.dot(d))*.501f,int(at),int(vertices.size()-at),sea});
        }
    }
    enum DrawRange {All,Land,Sea};
    void visible(V eye,Axes view,float ty,float aspect,DrawRange which=All){
        glBindVertexArray(vao);
        float tx=ty*aspect,lx=std::sqrt(1+tx*tx),ly=std::sqrt(1+ty*ty);
        int first=0,n=0;
        for(auto& c:chunks){
            if(which!=All && c.sea!=(which==Sea))continue;
            V q=c.center-eye;float depth=q.dot(view.f);
            if(depth< -c.radius||std::abs(q.dot(view.r))>depth*tx+c.radius*lx||
               std::abs(q.dot(view.u))>depth*ty+c.radius*ly)continue;
            if(first+n!=c.start){if(n)glDrawArrays(GL_TRIANGLES,first,n);first=c.start;n=0;}
            n+=c.count;
        }
        if(n)glDrawArrays(GL_TRIANGLES,first,n);
    }
    void upload(const Scene& scene,bool fixed=false){
        vertices.clear();chunks.clear();
        if(fixed){
            vertices.reserve(scene.triangles.size()+scene.solids.size()*92);
            bakeChunks(scene);stream(true);return;
        }
        for(auto& s:scene.solids)expand(s);
        if(vertices.capacity()<vertices.size()+scene.triangles.size())
            vertices.reserve(vertices.size()+scene.triangles.size()+8192);
        for(auto& v:scene.triangles)vertices.push_back({v.p,v.n,rgb(v.tint&0xffffffu),float(v.tint>>24)});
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
uniform int shadowPass,kind,village;
out vec3 P,N,C;
out vec3 shadowPosition;
flat out int material;
void main() {
 vec3 d=int(surface+.5)==14?at:at-eye;
 if(kind==4 && shadowPass==0){
    // Move the expanded contour a little behind the layered body mesh.
    float thickness=clamp(.00091*length(d),.091,.31);
    d+=normal*thickness+normalize(d)*(thickness*2.32);
 }
 float w=dot(d,forward);
 vec3 L=normalize(vec3(-.79,-.91,1.26));
 vec3 T=normalize(cross(L,vec3(0,0,1)));
 vec3 R=cross(T,L);
 vec3 q=at-vec3(village==2?0.:village==1?1110.:600.,0,140);
 float span=village==2?17900.:village==1?4520.:2440.;
 vec3 lightSpace=vec3(dot(q,T)/span,dot(q,R)/span,-dot(q,L)/(village==2?26600.:5820.));
 gl_Position=shadowPass==1?vec4(lightSpace,1.):vec4(dot(d,right)*lens.x,dot(d,up)*lens.y,1.00012*w-6.00036,w);
 shadowPosition=.5*lightSpace+.5;
 material=int(surface+.5); P=material==14?at+eye:at; N=normal; C=col;
 if(shadowPass==0 && material==14)gl_Position.z=gl_Position.w*.999999;
 if(shadowPass==1 && (material==14||material==27))gl_Position=vec4(2.,2.,2.,1.);
}
)GL";
constexpr const char* WorldFS=R"GL(#version 300 es
precision highp float;
precision highp int;
in vec3 P,N,C,shadowPosition;
flat in int material;
uniform vec3 eye,forward;
uniform int kind,quality,shadowPass;
uniform vec3 muzzle,flash,body,basis,phase,subsurface;
uniform int externalView,indoor,gearId,village;
uniform vec3 itemOrigin,itemAlong,itemUp;
uniform highp sampler2DArray surfaces;
uniform highp sampler2D sunDepth;
uniform highp sampler2D motionDepth;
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
float movingShadow(){
 if(quality==0||kind!=0||P.z>(village==2?1550.:595.)||indoor==1)return 1.;
 vec3 q=shadowPosition;
 if(any(greaterThan(abs(q.xy-.5),vec2(.498))))return 1.;
 vec2 coord=q.xy*1536.-.5,f=fract(coord);
 vec2 p=(floor(coord)+.5)/1536.;
 float a=q.z-.00043;
 float x=step(a,texture(motionDepth,p).r);
 float y=step(a,texture(motionDepth,p+vec2(1.,0.)/1536.).r);
 float z=step(a,texture(motionDepth,p+vec2(0.,1.)/1536.).r);
 float w=step(a,texture(motionDepth,p+vec2(1.)/1536.).r);
 return mix(mix(x,y,f.x),mix(z,w,f.x),f.y);
}
float shadow(float ndl){
 if(shadowPass!=0 || kind>=2)return 1.;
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
 vec2 coord=vec2(.32+atan(dir.y,dir.x)*.159155,.5-asin(clamp(dir.z,-1.,1.))*.31831);
 vec3 c=textureLod(surfaces,vec3(coord,20.),0.).rgb;
 return c*vec3(.95,.99,1.06)+.036;
}
void main(){
 if(kind==4 && shadowPass==0){frag=vec4(.037,.058,.083,1.);return;}
 vec3 n=normalize(N), V=normalize(eye-P);
 vec2 uv=abs(n.z)>.71?P.xy:(abs(n.y)>.71?P.xz:P.yz);
 if(material>=22 && material<=26){
   if(shadowPass==1)discard;
   // Local space noise keeps the fracture fixed to the surface, including
   // on moving plates. Collapse subpixel details with distance.
   vec2 q=(C.xy-.5)*4.30;
   float r=length(q),px=clamp(max(length(dFdx(q)),length(dFdy(q))),.002,1.);
   if(r>2.10)discard;
   vec2 seed=C.z*vec2(98.14,65.57);
   vec2 cell=q*(material==23?vec2(.67,2.1):vec2(1.1,.93))+seed;
   float pit=noise(cell*2.15);
   float chip=noise(cell*6.9+1.2);
   float grit=noise(cell*17.3);
   float speck=hash(floor(cell*42.));
   vec2 d=q/max(.001,r);
   float scallop=noise(d*4.6+seed);
   float fine=1.-smoothstep(.04,.39,px);
   float rough=.52*(pit-.5)+.26*(chip-.5)+.33*(scallop-.5)+fine*(.17*(grit-.5)+.085*(speck-.5));
   float depthShade=1.-abs(dot(n,V));
   float core=r+rough*.76+depthShade*.22*dot(d,vec2(.52,-.83));
   float edge=r+rough*1.21+.18*(grit-.5);
   bool metal=material==22,wood=material==23,brick=material==24,glass=material==25;
   float cut=metal?.78:.96;
   float fleck=chip*.5+grit*.3+speck*.20;
   float crack=0.;
   if(r>.53&&fine>.03){
      // The coordinates of each fissure wander at two frequencies.
      for(int j=0;j<7;j++){
         float k=float(j);
         float a=6.28318*(k*.142857+hash(seed+k)*.127+C.z);
         vec2 axis=vec2(cos(a),sin(a));
         float dist=dot(q,axis);
         float across=dot(q,vec2(-axis.y,axis.x));
         float jag=(noise(vec2(dist*7.4,k+seed.y))-.5)*.19+(grit-.5)*.091;
         float end=.97+hash(seed-k-.43)*(glass?1.09:.80);
         float w=(metal?.023:.041)*clamp((end-dist)*1.63,0.,1.);
         float split=1.-smoothstep(w,w+px*.67,abs(across+jag));
         if(dist>.59&&dist<end)crack=max(crack,split);
      }
   }
   bool hair=crack*fine>.42;
   bool dust=fine>.43&&r<1.55&&fleck>.77+.19*(r-1.);
   if(edge>cut && core>.6 && !hair && !dust)discard;
   float gritLight=(grit-.5)*.38+(speck-.5)*.30;
   float lip=.58-.37*d.y+.23*d.x+.62*(chip-.5)+fine*gritLight;
   vec3 clay=metal?vec3(.78,.73,.63):brick?vec3(.79,.451,.275):wood?vec3(.74,.49,.29):glass?vec3(.69,.88,.99):vec3(.75,.69,.59);
   vec3 deep=vec3(.048,.037,.034)*(.65+.32*pit+.34*grit);
   vec3 rock=clay*max(.09,lip+.16*(scallop-.5))*(.54+.46*smoothstep(.36,.79,core));
   float bevel=smoothstep(.35,.71,core);
   vec3 col=mix(deep,rock,bevel*bevel);
   float bevelLight=(1.-smoothstep(.04,.147,abs(core-.707)))*max(0.,.2-d.y*.46);
   col+=bevelLight*vec3(.51,.42,.33)*(.44+.68*grit);
   if(hair&&r>.69)col=glass?clay:clay*.18;
   if(dust&&r>cut&&!hair)col=clay*(.7+.38*grit);
   float vis=shadow(max(.0,dot(n,normalize(vec3(-.79,-.91,1.26)))));
   col*=.69+.31*vis;
   col=mix(col,vec3(.75,.8,.85),.53*smoothstep(890.,village==2?20400.:village==1?8730.:4950.,length(eye-P)));
   frag=vec4(col,1.);return;
 }
 if(material==8){
   vec4 foliage=texture(surfaces,vec3(C.xy,21.));
   if(foliage.a<.384)discard;
   if(shadowPass==1){frag=vec4(1.);return;}
   float l=dot(n,normalize(vec3(-.79,-.91,1.26)))*.5+.5;
   vec3 albedo=foliage.rgb/max(.46,foliage.a);
   vec3 lit=albedo*vec3(1.31,.98,.87)*C.z*(.48+.8*l*shadow(l));
   frag=vec4(mix(lit+vec3(.017,.032,.028),vec3(.75,.87,1.),smoothstep(790.,village==2?20900.:village==1?7160.:4400.,length(P-eye))*.57),1.);return;
 }
 if(shadowPass==1){frag=vec4(1.);return;}
 if(material==14){
    vec3 sky=atmosphere(-V);
    if(village==2){
        float horizon=smoothstep(.01,.36,-V.z);
        sky=mix(vec3(.77,.878,.935),sky*vec3(.78,.91,1.08),horizon);
        sky+=vec3(.20,.159,.091)*pow(max(0.,dot(-V,normalize(vec3(-.79,-.91,1.26)))),18.);
    }
    // Offshore cells have no seabed mesh. Below the horizon the missing
    // floor should return deep water radiance, never reflected sky.
    if(subsurface.z>0. && V.z>.001)sky=subsurface;
    frag=vec4(sky,1.);return;
 }
 if(material==27){
    float time=phase.x;
    vec2 p=P.xy*.0081;
    float depth=clamp(C.r,0.,1.);
    float wave=noise(p*.84+vec2(.49,-.27)*time);
    float crossWave=noise(p*vec2(1.05,2.91)-vec2(.45,.91)*time);
    float ripples=quality==0?wave:noise(p*vec2(4.12,8.75)+time*vec2(1.45,-1.28));
    float collar=length(body.xy-P.xy);
    vec2 sweep=(body.xy-P.xy)/max(1.,collar);
    float wake=(1.-smoothstep(35.,173.,collar))*min(phase.z,1.);
    float back=max(phase.z-1.,0.);
    float drive=clamp(flash.z,0.,1.);
    float rippleSin=sin(collar*.136-time*6.5+5.7*wave+2.43*crossWave);
    wake*=.38+.62*drive;
    vec3 normal=normalize(vec3(wave-.5,crossWave-.5,2.92)+vec3(.29,-.21,.08)*(ripples-.5)
                      +vec3(sweep,0.)*(wake*.76*rippleSin));
    float fresnel=pow(1.-clamp(dot(normal,V),0.,1.),3.2);
    float light=dot(reflect(-V,normal),normalize(vec3(-.79,-.91,1.26)));
    vec3 deep=mix(vec3(.19,.77,.72),vec3(.035,.32,.48),smoothstep(0.,.9,depth));
    vec3 water=deep*(.83+.24*wave+.14*crossWave)+vec3(.016,.042,.052)*ripples;
    water=mix(water,vec3(.62,.84,.92),.63*fresnel);
    water+=vec3(1.,.96,.82)*1.7*pow(max(light,0.),128.);
    float lace=depth+.029*sin(p.x+p.y+time*2.)+.07*(wave-.5)+.04*(ripples-.5);
    float foam=(1.-smoothstep(.011,.038,abs(lace-.039)))*(.55+.45*crossWave);
    foam+=smoothstep(.695,.86,crossWave*.75+ripples*.25)*.32;
    float dist=length(P-eye);
    if(phase.z>.5){
        foam+=smoothstep(.46,.99,rippleSin)*wake*(.055+.26*ripples);
        vec2 side=vec2(-basis.y,basis.x);
        vec2 q=vec2(dot(body.xy-P.xy,basis.xy),dot(body.xy-P.xy,side));
        float track=abs(abs(q.y)-(.23*max(0.,q.x)+24.+5.*sin(q.x*.05+time*3.)));
        float trail=drive*(1.-smoothstep(43.,339.,q.x))*smoothstep(-61.,34.,q.x);
        track=abs(track+14.*(wave-.42)+9.*(crossWave-.53));
        foam+=trail*(1.-smoothstep(0.,10.+16.*back,track))*(.14+.48*back)*(.3+1.13*ripples);
        float kick=length((q-vec2(112.,0.))*vec2(.74,1.));
        foam+=drive*back*(1.-smoothstep(5.,48.,kick))*(.15+.69*ripples);

    }
    water=mix(water,vec3(.91,.99,1.),clamp(foam,0.,1.));
    float alpha=1.;
    if(subsurface.z>0.){
        float seeThrough=(1.-smoothstep(121.,246.,collar))*smoothstep(.07,.65,V.z);
        alpha-=seeThrough*(.66-.27*clamp(foam,0.,1.))*(1.-.8*fresnel);
    }
    frag=vec4(mix(water,vec3(.77,.878,.935),smoothstep(6400.,36000.,dist)*mix(1.,.31,smoothstep(1300.,10400.,eye.z))),alpha);return;
 }
 if(material==28){
    float blend=smoothstep(.15,.81,C.r+.26*(noise(P.xy*.013)-.5));
    vec3 meadow=texture(surfaces,vec3(P.xy/311.,16.)).rgb;
    float grit=noise(P.xy*.31),patches=noise(P.xy*.0029);
    if(quality>0){
        vec3 detail=texture(surfaces,vec3(P.xy/139.,18.)).rgb;
        grit=mix(grit,dot(detail,vec3(.35,.55,.1)),.58);
    }
    vec3 lawn=meadow*vec3(.89,1.05,.74)*(.84+.38*patches);
    lawn=mix(lawn,vec3(.412,.525,.22),.27);
    vec3 sand=vec3(.90,.785,.57)*(.93+.106*grit+.097*(patches-.5));
    sand*=.66+.34*smoothstep(0.,53.,P.z);
    float lambert=max(0.,dot(n,normalize(vec3(-.79,-.91,1.26))));
    float shade=min(movingShadow(),shadow(lambert));
    vec3 ground=mix(sand,lawn,blend)*(.56+.64*lambert*shade);
    if(externalView==1)ground*=.58+.42*smoothstep(11.,58.,distance(P,body));
    frag=vec4(mix(ground,vec3(.74,.843,.90),smoothstep(2000.,25500.,length(P-eye))*mix(.71,.2,smoothstep(1300.,10400.,eye.z))),1.);return;
 }
 vec3 L=normalize(vec3(-.79,-.91,1.26));
 float nl=clamp(dot(n,L),0.,1.);
 float motion=movingShadow();
 float vis=min(shadow(nl),motion);
 bool hand=kind>=2;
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
 vec3 local=P;
 vec3 frameN=n;
 if(hand){
    vec3 along=normalize(basis), across=vec3(-along.y,along.x,0);
    vec3 pos=P-body;
    local=vec3(dot(pos,along),dot(pos,across),pos.z);
    frameN=vec3(dot(n,along),dot(n,across),n.z);
 }
 bool rifle=kind==2 && (material==7||material==12);
 bool prop=rifle || (kind==2 && (material==15||material==21));
 mat3 itemAxes=mat3(itemAlong,cross(itemUp,itemAlong),itemUp);
 if(prop){
    local=transpose(itemAxes)*(P-itemOrigin);
    frameN=transpose(itemAxes)*n;
 }
 vec3 A,B;
 if(abs(frameN.z)>.694){A=vec3(1,0,0);B=vec3(0,1,0);}
 else if(abs(frameN.y)>.7){A=vec3(1,0,0);B=vec3(0,0,1);}
 else{A=vec3(0,1,0);B=vec3(0,0,1);}
 vec2 atlasUV=vec2(dot(local,A),-dot(local,B));
 int layer=-1;
 float tile=200.,relief=.72,gloss=.0;
 if(material==2){layer=0;tile=322.;relief=1.23;}
 else if(material==3){layer=2;tile=259.;relief=.48;}
 else if(material==4){
    layer=4;tile=251.;relief=.81;
    if(abs(n.x)>abs(n.y)){A=vec3(0,1,0);B=vec3(-sign(n.x),0,0);}
    else{A=vec3(1,0,0);B=vec3(0,-sign(n.y),0);}
    atlasUV=vec2(dot(P,A),-dot(P,B)*1.164);
 }
 else if(material==5){layer=6;tile=393.;relief=.77;}
 else if(material==7||material==13||material==19){layer=8;tile=hand?48.:117.;relief=.46;}
 else if(material==12||material==15||material==20){layer=10;tile=hand?39.:139.;relief=.23;}
 else if(material==16){layer=12;tile=18.;relief=.44;}
 else if(material==17){layer=14;tile=27.;relief=.43;}
 else if(material==9||material==8){layer=16;tile=material==9?255.:151.;relief=1.;}
 else if(material==10){layer=18;tile=193.;relief=.81;}
 if(layer>=0){
    vec2 at=atlasUV/tile;
    vec4 albedo=texture(surfaces,vec3(at,float(layer)));
    vec4 detail=texture(surfaces,vec3(at,float(layer+1)));
    vec3 mapN=detail.xyz*2.-1.;
    if(prop){ A=itemAxes*A;B=itemAxes*B; }
    else if(hand){
       A=vec3(A.x*basis.x-A.y*basis.y,A.x*basis.y+A.y*basis.x,A.z);
       B=vec3(B.x*basis.x-B.y*basis.y,B.x*basis.y+B.y*basis.x,B.z);
    }
    if(quality>0){
       vec3 bump=mapN.x*A+mapN.y*B;
       n=normalize(n+(bump-dot(n,bump)*n)*relief);
       nl=clamp(dot(n,L),0.,1.);
    }
    float lum=dot(albedo.xyz,vec3(.34,.48,.18));
    float occ=mix(.34,1.,albedo.a);
    gloss=1.-detail.a;
    if(layer==0){
       base=albedo.rgb*vec3(.87,.85,.83)*mix(vec3(1.),C*vec3(1.53,2.,2.63),.32);
       base=mix(base,vec3(.325,.252,.2),.058);
       shade=occ*(.818+.168*grain3+.074*(grain2-.5))*(.76+.24*smoothstep(4.,113.,P.z));
    }else if(layer==2){
       base=C*(.77+.23*lum/.722);
       shade=occ*(.947+.11*(grain3-.5));
       shade*=.84+.16*smoothstep(309.,419.,P.z);
       shade*=.79+.21*(1.-smoothstep(499.,607.,P.z));
    }else if(layer==4){base=albedo.rgb*vec3(1.15,1.067,.995);shade=occ*.951;}
    else if(layer==6){
       base=albedo.rgb*vec3(1.175,1.244,1.325);
       shade=occ*(.847+.223*noise(P.xy*.0063)+.089*grain3);
       shade*=.74+.26*smoothstep(0.,180.,min(910.-abs(P.y),1490.-P.x));
    }else if(layer==8){
       base=C*(.47+.53*lum/.208);
       if(hand)base=mix(base,albedo.rgb*vec3(1.97,1.67,1.41),.36);
       shade=occ*.97;spec=hand?.24:.055;
    }else if(layer==10){
       float polish=clamp(lum/.28,.54,1.8);
       base=C*(.71+.29*polish);
       spec=material==15?.115:material==20?.4:.49;
       shade=occ*(.935+.14*grain);
    }else if(layer==12){
       base=C*(.27+.73*lum/.667);shade=occ*(.86+.18*grain+.054*grain2);
       if(hand&&externalView==1){
           float dyePatch=fbm(floor((local.xy+local.z*vec2(.37,1.))*.96)*.081);
           float mask=smoothstep(.42,.46,dyePatch)+smoothstep(.58,.605,dyePatch);
           base*=.848+.164*mask;
           if(C.b>C.r)base+=.048*vec3(.63,.75,.9)*step(.69,dyePatch);
       }
       spec=.084;
    }else if(layer==14){base=C*(.52+.48*lum/.206);spec=.185;shade=occ;}
    else if(layer==16){
       base=C*(.52+.56*lum/.552);
       if(material==8){
         shade=(.55+.56*noise(P.xy*.07+P.z*.03)+.085*grain)*occ;
         nl=.17+.78*max(dot(n,L),0.);
       }
    }else{base=C*(.65+.35*lum/.54);shade=occ*(.89+.12*grain3);}
 }
 float up=clamp(.55+.45*n.z,0.,1.);
 vec3 skyLight=mix(vec3(.373,.359,.362),vec3(.807,.872,.935),up);
 vec3 sunlight=vec3(.67,.592,.488)*nl*vis;
 float ao=mix(.64,1.,motion);
 if(!hand){
    if(P.z<6.){
       if(externalView==1){
          vec2 bodyUV=P.xy-body.xy;
          vec2 shadowDir=vec2(.651,.759);
          float along=clamp(dot(bodyUV,shadowDir),0.,143.);
          vec2 delta=bodyUV-shadowDir*along;
          float dist=length(delta);
          float foot=1.-smoothstep(9.,51.,length(bodyUV));
          float castShade=(quality==0||indoor==1)?1.-smoothstep(15.,28.,dist):0.;
          ao*=1.-.48*foot-.29*castShade;
       }
       if(village==0)for(int i=0;i<5;i++){
          vec2 centre=vec2(930.+float((i+1)%3)*162.,float(i-2)*289.);
          vec2 d=(P.xy-centre)*vec2(.013,.014);
          ao*=1.-.47*max(0.,1.-dot(d,d));
       }
    }
    if(P.x>1130.&&P.x<1690.&&P.y< -510.&&P.y> -1108.&&P.z<278.)ao*=.89-.44*smoothstep(1130.,1520.,P.x);
    if(P.z>5.&&P.z<49.&&material!=8)ao*=.73+.27*smoothstep(0.,46.,P.z);
 }else{
    skyLight=vec3(.69,.74,.792)*(.72+.34*up);
    sunlight*=.81;
 }
 vec3 color=base*shade*(skyLight*ao+sunlight);
 vec3 H=normalize(V+L);
 float sheen=pow(max(dot(n,H),0.),hand?46.:26.);
 color+=spec*(sheen*vis*vec3(1.,.92,.82)+vec3(.28,.36,.43)*(rim+.36*max(n.z,0.)));
 if(material==20){
    color+=vec3(1.,.74,.27)*(.175*rim+.73*pow(max(dot(n,H),0.),15.)+.218*max(n.z,0.));
 }
 if(material==6){
    vec3 ray=reflect(-V,n);
    vec3 mirror=atmosphere(ray);
    color=mix(base*(.6+.31*vis),mirror*vec3(.81,.91,.97),.25+.25*rim);
 }
 if(hand){
    if(material==12||material==20){
        vec3 d=reflect(-V,n);
        color+=atmosphere(d)*(.031+.16*gloss+.06*max(n.z,0.))*(.42+rim);
        float brushed=smoothstep(.65,.97,noise(vec2(local.x*1.3,local.y*43.+local.z*34.)));
        color+=vec3(.08,.075,.068)*brushed*(.12+rim);
    }
 }
 if(kind==1 && material==16){
    float roll=.5+.5*dot(n,normalize(vec3(.21,-.51,.77)));
    color=color*(.88+.19*roll)+vec3(.075,.091,.112)*rim*(.35+.65*roll);
 }
 if(hand||kind==1){
    if(material==21){
       vec3 ray=reflect(-V,n);
       vec3 reflected=atmosphere(ray);
       vec3 tint=clamp(.086+1.08*C,.1,1.);
       color=vec3(.168,.144,.131)*tint+reflected*tint*(.255+.80*smoothstep(-.18,.36,ray.z));
       float fres=pow(1.-clamp(abs(dot(n,V)),0.,1.),4.);
       float sky=smoothstep(-.11,.18,ray.z);
       float line=1.-smoothstep(.012,.115,abs(ray.z-.09));
       vec3 horizon=mix(vec3(.058,.081,.071),vec3(.66,.81,.97),sky);
       color=mix(color,horizon*(.49+.51*tint),.17+.32*fres);
       color+=vec3(.19,.13,.06)*pow(max(dot(ray,L),0.),18.);
       color+=line*vec3(.17,.19,.20)*(.37+.49*tint);
       if(kind==2 && gearId==7){
          float lens=clamp(length(local.yz-vec2(0.,9.36))/3.06,0.,1.);
          color*=1.-.47*smoothstep(.71,.99,lens);
          float halo=1.-smoothstep(.008,.07,abs(lens-.85));
          color+=vec3(.12,.31,.36)*halo*(.58+.42*frameN.z);
       }
    }
 }
 if(hand){
    float outline=clamp(dot(n,vec3(.38,.33,.83)),0.,1.);
    if(externalView==1){
       float fillLight=max(dot(n,normalize(vec3(.24,-.65,.88))),0.);
       color+=vec3(.083,.095,.104)*fillLight*max(.14,up);
       color*=.891+.175*smoothstep(-.25,.75,n.z);
    }
    color+=vec3(.091,.086,.079)*outline*(.15+rim);
 }
 if(indoor==1){
    float sideBar=smoothstep(510.,970.,abs(P.y));
    float depthGlow=smoothstep(757.,1528.,P.x);
    float stripDistance=abs(mod(P.y+144.5,289.)-144.5);
    float cone=exp(-stripDistance*stripDistance*.000094);
    vec3 overhead=vec3(.74,.82,.91)*(.55+.58*max(n.z,0.));
    vec3 bounce=mix(vec3(.24,.38,.53),vec3(.92,.59,.29),sideBar);
    vec3 bay=vec3(.23,.66,.96)*(.25+.81*cone)*depthGlow;
    vec3 lamp=overhead+bounce*.46+bay*.72;
    float seam=abs(mod(P.x+180.,360.)-180.);
    float row=abs(mod(P.y+182.,364.)-182.);
    float puddle=exp(-seam*seam*.000082-row*row*.00012);
    if(!hand){
       vec3 roomLight=base*shade*lamp*ao;
       if(P.z<4. && n.z>.7){
           float trail=exp(-row*row*.00069);
           roomLight+=vec3(.18,.28,.365)*(puddle+.48*trail)*(.27+rim*1.82);
           roomLight+=depthGlow*vec3(.04,.093,.142)*cone;
           roomLight*=.79+.21*smoothstep(0.,189.,950.-abs(P.y));
       }
       if(material==6)roomLight=vec3(.056,.112,.174)+.17*vec3(.64,.76,.96)*rim+roomLight*.4;
       color=mix(roomLight,color,.12)+vec3(.048,.077,.1)*spec*(.72+rim);
    }else color=color*vec3(.87,.95,1.06)+vec3(.07,.15,.2)*rim;
 }
 if(rifle){
    if(material==7){
        float line=noise(vec2(local.x*.173,(local.z+sin(local.x*.43+local.y)*.17)*5.9));
        color*=vec3(1.11,.947,.84)*(.74+.47*line);
        color+=vec3(.16,.093,.041)*pow(max(0.,dot(reflect(-V,n),normalize(vec3(-.46,.67,.66)))),12.);
    }else{
        float span=abs(dFdx(local.x))+abs(dFdy(local.y))+fwidth(local.z);
        float fine=1.-smoothstep(.16,.65,span);
        float streak=noise(vec2(local.x*.83,local.z*11.+local.y*10.));
        float wear=smoothstep(.69,.91,streak)*(.29+.61*rim)*fine;
        float clearcoat=pow(clamp(dot(n,normalize(V+vec3(-.28,.38,.864))),0.,1.),48.);
        float skyStripe=1.-smoothstep(.06,.51,abs(reflect(-V,n).z-.36));
        float edge=1.-smoothstep(.78,.994,max(abs(frameN.x),max(abs(frameN.y),abs(frameN.z))));
        color=color*vec3(.888,.937,.995)+vec3(.14,.14,.13)*wear+vec3(.24,.27,.30)*clearcoat;
        color+=vec3(.074,.09,.106)*skyStripe*(.43+rim+gloss);
        color+=vec3(.116,.113,.099)*edge*(.41+.59*max(0.,n.z));
        if(quality>0){
            float grain=noise(vec2(.21*local.x,.63*(local.y+local.z)));
            float rub=pow(max(dot(n,H),0.),13.)*(.25+.75*grain);
            color+=vec3(.115,.116,.125)*rub;
            color*=.968+.059*grain;
        }
    }
 }
 if(quality>0 && kind>0 && (material==16||material==17||material==15)){
    // Suppress subpixel threads at distance. The cloth sheen is broad,
    // hide gets a tighter glint, rubber a shallow crosshatch.
    vec2 twill=vec2(atlasUV.x+atlasUV.y,atlasUV.x-atlasUV.y);
    float resolve=1.-smoothstep(.10,.54,max(fwidth(twill.x),fwidth(twill.y)));
    float texel=sin(twill.x*11.7)*sin(twill.y*10.35);
    float glint=pow(max(0.,dot(n,H)),material==17?23.:10.);
    float fuzz=pow(rim,2.)*(.32+.68*max(0.,n.z));
    color*=1.+(.022+(material==15?.062:.027))*texel*resolve;
    color+=vec3(.075,.081,.089)*fuzz*(material==16?1.:.37);
    color+=vec3(.129,.112,.103)*glint*(material==17?.79:.14);
 }
 if(kind==3 && material!=21){
    // Smooth fabric bounce and cloth edges. Lighting stays locked to
    // the room as the shoulders twist and the head counter-rotates.
    float facing=abs(dot(n,V));
    float sun=max(dot(n,normalize(vec3(.26,-.48,.85))),0.);
    vec3 ambient=mix(vec3(.37,.43,.49),vec3(.84,.83,.76),.5+.5*n.z);
    vec3 diffuse=C*(ambient+sun*.48)*mix(vec3(1.),vec3(.88,1.,1.07),float(indoor));
    color=mix(color,diffuse,.32);
    float micro=noise(atlasUV*2.4);
    if(material==16){
        vec3 dp=P-body;
        vec2 textile=vec2(dot(dp.xy,vec2(-basis.y,basis.x)),dp.z);
        float weave=noise(floor(textile*vec2(.31,.54))+phase.y*11.);
        float breakup=smoothstep(.32,.75,weave*.62+.38*noise(textile*.076));
        color*=.855+.145*micro+.154*breakup+.112*pow(1.-facing,3.);
        color+=(.018+.012*breakup)*vec3(.81,.84,.90);
        color*=1.-.21*flash.y;
        color+=flash.y*pow(rim,3.)*vec3(.12,.175,.18);
    }
    color+=vec3(.98,.84,.71)*rim*(.043+.083*sun);
    color*=mix(.66,1.,smoothstep(.01,.108,facing));
 }
 if(village==1 && !hand){color=(color-.32)*1.056+.32; color+=vec3(.044,.029,.019)*nl*vis;}
 if(material==1)color=C*1.06;
 if(material==18)color=C*.58;
 if(!hand){
    color=mix(color,indoor==1?vec3(.26,.41,.57):vec3(.792,.833,.858),smoothstep(420.,(village==2?23500.:village==1?8610.:5220.)+min(4800.,max(0.,eye.z-310.)*3.6),distance(eye,P))*(village==2?mix(.72,.22,smoothstep(1300.,10400.,eye.z)):.75));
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
 if(kind==3 && subsurface.z>0. && P.z<0.){
    float attenuation=exp(P.z*.027);
    float caustic=.5+.5*sin(.25*P.x+.141*P.y+phase.x*4.6+2.1*sin(.18*P.y-phase.x*3.));
    color=mix(subsurface,color*vec3(.79,.97,1.08)+vec3(.023,.071,.09)*caustic,attenuation);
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
    GLuint fxProgram=0,materialArray=0;
    static constexpr int layers=22, layerSize=768, layerBytes=layerSize*layerSize*4;
    int currentSite=0;
    void loadLayer(int i,const void* data){
        glActiveTexture(GL_TEXTURE2);
        if(!i){
            glGenTextures(1,&materialArray);glBindTexture(GL_TEXTURE_2D_ARRAY,materialArray);
            glTexStorage3D(GL_TEXTURE_2D_ARRAY,10,GL_RGBA8,layerSize,layerSize,layers);
            glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        }
        glBindTexture(GL_TEXTURE_2D_ARRAY,materialArray);
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,0,0,i,layerSize,layerSize,1,GL_RGBA,GL_UNSIGNED_BYTE,data);
        if(i==layers-1){
            glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
            bakeSun();
        }
        glActiveTexture(GL_TEXTURE0);
    }
    void bakeSun(){
            glEnable(GL_DEPTH_TEST);glDisable(GL_BLEND);glUseProgram(world);glBindFramebuffer(GL_FRAMEBUFFER,sunFbo);
            glViewport(0,0,2048,2048);glClear(GL_DEPTH_BUFFER_BIT);
            glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,0);
            glUniform1i(glGetUniformLocation(world,"village"),(currentSite>=2?currentSite-1:0));
            glUniform1i(glGetUniformLocation(world,"shadowPass"),1);
            room.render();
            glBindFramebuffer(GL_FRAMEBUFFER,0);
            glUniform1i(glGetUniformLocation(world,"shadowPass"),0);
            glBindTexture(GL_TEXTURE_2D,sunTex);
            glActiveTexture(GL_TEXTURE0);
            if(sx&&sy)glViewport(0,0,sx,sy);
    }
    // Dynamic silhouettes use a smaller separate depth map. Re-baking the
    // buildings on every frame is deliberately avoided on mobile GPUs.
    GLuint sunTex=0,sunFbo=0,motionTex=0,motionFbo=0;
    float lastCast=-100;
    int lastPassSite=-1;
    bool lastExternal=false;
    void castMoving(const UI& ui){
        if(!ui.cfg.quality||currentSite==1){lastPassSite=-1;return;}
        // Reuse just the previous depth pass above 100 Hz. The actors, effects
        // and input are still rendered on every frame. Never reuse across maps.
        float interval=ui.cfg.quality==1?.027f:(ui.cfg.rate>=3?1.6f/fpsLimit(ui.cfg.rate):.011f);
        if(interval>0&&lastPassSite==currentSite&&lastExternal==ui.thirdPerson()&&
           ui.visualTime>=lastCast&&ui.visualTime-lastCast<interval&&ui.clock>.04f)return;
        lastPassSite=currentSite;lastCast=ui.visualTime;lastExternal=ui.thirdPerson();
        glActiveTexture(GL_TEXTURE0+3);glBindTexture(GL_TEXTURE_2D,0);
        glBindFramebuffer(GL_FRAMEBUFFER,motionFbo);
        glViewport(0,0,1536,1536);glClear(GL_DEPTH_BUFFER_BIT);
        glUniform1i(glGetUniformLocation(world,"shadowPass"),1);
        glUniform1i(glGetUniformLocation(world,"kind"),1);
        targets.render();
        if(ui.thirdPerson()){actor.render();weapon.render();}
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glBindTexture(GL_TEXTURE_2D,motionTex);glActiveTexture(GL_TEXTURE0);
        glUniform1i(glGetUniformLocation(world,"shadowPass"),0);
        glViewport(0,0,sx,sy);
    }
    GLuint world=0,flat=0,atlas=0,pixels=0,overlay=0;
    int sx=0,sy=0;
    std::string error;
    std::map<int,std::pair<int,float>> glyphs;
    Batch room,targets,weapon,actor;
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
        glGenFramebuffers(1,&motionFbo);glBindFramebuffer(GL_FRAMEBUFFER,motionFbo);
        glGenTextures(1,&motionTex);glBindTexture(GL_TEXTURE_2D,motionTex);
        glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,1536,1536,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,motionTex,0);
        glDrawBuffers(1,&empty);glReadBuffer(GL_NONE);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)error+="No motion depth";
        glBindTexture(GL_TEXTURE_2D,atlas);
        glViewport(0,0,2048,2048);glEnable(GL_DEPTH_TEST);glClear(GL_DEPTH_BUFFER_BIT);
        glUseProgram(world);glUniform1i(glGetUniformLocation(world,"surfaces"),2);
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glUniform1i(glGetUniformLocation(world,"shadowPass"),0);
        glUniform1i(glGetUniformLocation(world,"sunDepth"),1);
        glUniform1i(glGetUniformLocation(world,"motionDepth"),3);
        glActiveTexture(GL_TEXTURE0+3);glBindTexture(GL_TEXTURE_2D,motionTex);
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
    void render(UI& ui){
        if(!world||!sx||!sy||!error.empty())return;
        if(ui.cfg.site!=currentSite){
            currentSite=ui.cfg.site;geometry.hall(currentSite);
            staticWorld=geometry.solids;room.upload(geometry,true);
            ui.setWorld(staticWorld);bakeSun();
        }else if(ui.walls.empty())ui.setWorld(staticWorld);
        geometry.targets(ui,true,float(sx)/sy);targets.upload(geometry);
        geometry.handheld(ui,false);weapon.upload(geometry);
        if(ui.thirdPerson()){
            geometry.solids.clear();geometry.triangles.clear();
            geometry.operatorMesh(ui);actor.upload(geometry);
        }
        glEnable(GL_DEPTH_TEST);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);
        glClearColor(.52f,.65f,.69f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glUseProgram(world);
        auto vec=[&](const char* s,V p){glUniform3f(glGetUniformLocation(world,s),p.x,p.y,p.z);};
        glUniform1i(glGetUniformLocation(world,"indoor"),int(currentSite==1));
        glUniform1i(glGetUniformLocation(world,"village"),(currentSite>=2?currentSite-1:0));
        vec("body",ui.base());
        bool clearSea=currentSite==3&&ui.thirdPerson()&&ui.afloat();
        V column;
        if(clearSea){
            float depth=cap(-earth(ui.pos)*.56f/(255*.9f),0,1);
            float f=depth*depth*(3-2*depth);
            column=V{.19f,.77f,.72f}*(1-f)+V{.035f,.32f,.48f}*f;
        }
        vec("subsurface",column);
        vec("basis",Axes::rotation(ui.afloat()?ui.swimCourse:ui.bodyYaw()).f);
        glUniform1i(glGetUniformLocation(world,"externalView"),ui.thirdPerson()?1:0);
        auto view=ui.view();vec("eye",ui.eye());vec("forward",view.f);vec("right",view.r);vec("up",view.u);
        glUniform2f(glGetUniformLocation(world,"lens"),float(sy)/sx/ui.tanHalfVertical(),1/ui.tanHalfVertical());
        glUniform1i(glGetUniformLocation(world,"quality"),ui.cfg.quality);
        const auto pose=ui.pose();
        glUniform1i(glGetUniformLocation(world,"gearId"),ui.cfg.gear);
        vec("itemOrigin",pose.root);vec("itemAlong",pose.frame.f);vec("itemUp",pose.frame.u);
        vec("muzzle",pose.muzzle+pose.frame.f*4+pose.frame.u*2);
        vec("flash",{ui.heat(),ui.wet,ui.afloat()?ui.swimPower:0.f});
        vec("phase",{std::fmod(ui.visualTime,4096.f),float(ui.cfg.skinId),ui.afloat()?1.f+ui.backAmount():0.f});
        int kind=glGetUniformLocation(world,"kind");
        castMoving(ui);
        glUniform1i(kind,0);room.visible(ui.eye(),view,ui.tanHalfVertical(),float(sx)/sy,clearSea?room.Land:room.All);
        glUniform1i(kind,1);targets.render();
        if(!clearSea)particles.draw(ui,fxProgram,false);
        glUseProgram(world);
        if(!ui.thirdPerson())glClear(GL_DEPTH_BUFFER_BIT);
        else{
            if(ui.cfg.quality==1&&ui.screen==Inspect){glUniform1i(kind,4);actor.render();}
            glUniform1i(kind,3);actor.render();
        }
        if(clearSea){
            glUniform1i(kind,0);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            room.visible(ui.eye(),view,ui.tanHalfVertical(),float(sx)/sy,room.Sea);
            glDisable(GL_BLEND);particles.draw(ui,fxProgram,false);glUseProgram(world);
        }
        glUniform1i(kind,2);weapon.render();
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
