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
        V color=rgb(s.tint);
        V a=s.basis.f*(s.size.x*.5f),b=s.basis.r*(s.size.y*.5f),c=s.basis.u*(s.size.z*.5f);
        auto vert=[&](V p,V n){vertices.push_back({s.p+p,n,color,s.lit?1.f:0.f});};
        auto quad=[&](V p,V q,V r,V t,V n){
            vert(p,n);vert(q,n);vert(r,n);vert(p,n);vert(r,n);vert(t,n);
        };
        if(!s.cylinder){
            for(float d:{1.f,-1.f}){
                V p=a*d;quad(p-b-c,p+b-c,p+b+c,p-b+c,s.basis.f*d);
                p=b*d;quad(p-a-c,p+a-c,p+a+c,p-a+c,s.basis.r*d);
                p=c*d;quad(p-a-b,p+a-b,p+a+b,p-a+b,s.basis.u*d);
            }
        }else{
            int countSides=s.size.x>35?36:12;V p=a;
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
        if(!vao){
            glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);
            glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
            for(int i=0;i<4;i++) {
                glEnableVertexAttribArray(i);
                glVertexAttribPointer(i,i==3?1:3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(const void*)(uintptr_t(i)*12));
            }
        }
        vertices.clear();
        for(auto& s:scene.solids)expand(s);
        count=GLsizei(vertices.size());
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,count*sizeof(Vertex),vertices.data(),fixed?GL_STATIC_DRAW:GL_STREAM_DRAW);
        if(fixed)std::vector<Vertex>().swap(vertices);
    }
    void render(){glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,count);}
};
constexpr const char* WorldVS=R"GL(#version 300 es
layout(location=0) in vec3 at;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 col;
layout(location=3) in float glow;
uniform vec3 eye,forward,right,up;
uniform vec2 lens;
out vec3 P,N,C;
out float G;
void main() {
 vec3 d=at-eye;
 float w=dot(d,forward);
 gl_Position=vec4(dot(d,right)*lens.x,dot(d,up)*lens.y,1.002002*w-6.006006,w);
 P=at; N=normal; C=col; G=glow;
}
)GL";
constexpr const char* WorldFS=R"GL(#version 300 es
precision highp float;
in vec3 P,N,C;
in float G;
uniform vec3 eye,forward;
uniform int kind,quality;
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
void main(){
 vec3 n=normalize(N), viewDir=normalize(eye-P);
 bool hand=kind==2;
 vec3 sun=normalize(vec3(-.47,-.63,.81));
 float diffuse=max(0.,dot(n,sun));
 float sky=.5+.5*n.z;
 float rim=pow(1.-abs(dot(viewDir,n)),3.);
 float wear=1.;
 if(quality!=0 && G<.5){
   vec2 uv=abs(n.z)>.7?P.xy:(abs(n.y)>.7?P.xz:P.yz);
   bool timber=C.r>C.b*1.45 && C.g<.63 && !hand;
   vec2 coord=timber?uv*vec2(.012,.42):uv*(hand?.71:.036);
   wear=.915+.118*noise(coord)+.044*noise(coord*4.3);
   if(quality==2)wear+=.052*(hash(floor(uv*(hand?11.:1.3)))-.5);
 }
 float pool=1.;
 if(!hand){
   pool=1.-.27*smoothstep(525.,995.,abs(P.y))-.17*smoothstep(1320.,1600.,P.x);
   pool-=.1*smoothstep(455.,730.,P.z);
   pool*=.75+.25*smoothstep(0.,66.,P.z+max(n.z,0.)*79.);
 }
 vec3 light=vec3(.59,.64,.72)+sky*vec3(.20,.18,.15)+diffuse*vec3(.46,.40,.32);
 vec3 color=C*wear*light*pool;
 if(hand){
   float glint=pow(max(0.,dot(n,normalize(viewDir+sun))),18.);
   color+=vec3(.41,.55,.59)*(.38*rim+.3*glint);
 } else {
   float stripe=P.x+.55*P.y-P.z*.35;
   float q=abs(fract((stripe+82.)/422.)-.5);
   float sunshine=(1.-smoothstep(.24,.31,q))*(1.-smoothstep(0.,500.,P.z));
   sunshine*=.55+.45*smoothstep(-370.,720.,-P.y);
   sunshine*=.66+.34*smoothstep(.009,.02,abs(fract((stripe+82.)/105.5)-.5));
   color+=C*sunshine*vec3(.29,.25,.17)*(.38+.62*sky);
   if(P.z<4.8){
      float occlusion=1.;
      for(int j=0;j<5;j++){
        vec2 center=vec2(930.+float((j+1)%3)*162.,float(j-2)*289.);
        vec2 v=(P.xy-center-vec2(26.,31.))*vec2(.008,.01);
        float ds=dot(v,v);
        occlusion-=.41*max(0.,1.-ds);
      }
      occlusion*=.68+.32*smoothstep(0.,239.,1480.-P.x);
      occlusion*=.73+.27*smoothstep(0.,198.,895.-abs(P.y));
      color*=max(.39,occlusion);
      color+=vec3(.028,.039,.045)*rim;
   }
   color=mix(color,vec3(.88,.81,.72),smoothstep(380.,2290.,distance(eye,P))*.13);
 }
 color=mix(color,C*1.085,G);
 float v=dot(-viewDir,forward);
 color*=.87+.13*smoothstep(.43,.89,v);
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
    GLuint world=0,flat=0,atlas=0,pixels=0,overlay=0;
    int sx=0,sy=0;
    std::string error;
    std::map<int,std::pair<int,float>> glyphs;
    Batch room,targets,weapon;
    Scene geometry;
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
        world=program(WorldVS,WorldFS);flat=program(FlatVS,FlatFS);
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
        int kind=glGetUniformLocation(world,"kind");
        glUniform1i(kind,0);room.render();glUniform1i(kind,1);targets.render();
        glClear(GL_DEPTH_BUFFER_BIT);glUniform1i(kind,2);weapon.render();
        glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(flat);glUniform2f(glGetUniformLocation(flat,"viewport"),ui.width,ui.height);
        glBindTexture(GL_TEXTURE_2D,atlas);glBindVertexArray(overlay);glBindBuffer(GL_ARRAY_BUFFER,pixels);
        hud.clear();for(auto& cmd:ui.draw)paint(cmd);
        glBufferData(GL_ARRAY_BUFFER,hud.size()*sizeof(Pixel),hud.data(),GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES,0,GLsizei(hud.size()));
    }
};
} // namespace Loft
