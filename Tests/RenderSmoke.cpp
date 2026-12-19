// Linux host-only offscreen test. Link with Mesa libEGL.so.1 and libGLESv2.so.2.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cassert>
using GLuint=unsigned;using GLint=int;using GLenum=unsigned;using GLsizei=int;
#define GL_ARRAY_BUFFER 0x8892
#define GL_FLOAT 0x1406
#define GL_TEXTURE2 0x84C2
#define GL_TEXTURE_2D_ARRAY 0x8C1A
#define GL_RGBA8 0x8058
#define GL_RGBA 0x1908
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#define GL_FALSE 0
#define GL_TRUE 1
#define GL_ONE 1
#define GL_STATIC_DRAW 0x88E4
#define GL_STREAM_DRAW 0x88E0
#define GL_TRIANGLES 4
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_TEXTURE_2D 0xDE1
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_LINEAR 0x2601
#define GL_R8 0x8229
#define GL_RED 0x1903
#define GL_UNSIGNED_BYTE 0x1401
#define GL_DEPTH_TEST 0xB71
#define GL_BLEND 0xBE2
#define GL_CULL_FACE 0xB44
#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_DEPTH_BUFFER_BIT 0x100
#define GL_SRC_ALPHA 0x302
#define GL_ONE_MINUS_SRC_ALPHA 0x303
#define GL_FRAMEBUFFER 0x8D40
#define GL_DEPTH_COMPONENT24 0x81A6
#define GL_DEPTH_COMPONENT 0x1902
#define GL_UNSIGNED_INT 0x1405
#define GL_NEAREST 0x2600
#define GL_DEPTH_ATTACHMENT 0x8D00
#define GL_NONE 0
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_TEXTURE1 0x84C1
#define GL_TEXTURE0 0x84C0
extern "C" {
void glBindFramebuffer(unsigned,unsigned);void glGenFramebuffers(int,unsigned*);
void glFramebufferTexture2D(unsigned,unsigned,unsigned,unsigned,int);
void glReadBuffer(unsigned);void glDrawBuffers(int,const unsigned*);
unsigned glCheckFramebufferStatus(unsigned);void glActiveTexture(unsigned);
void* eglGetDisplay(void*);
int eglInitialize(void*,int*,int*);
int eglChooseConfig(void*,int*,void**,int,int*);
void* eglCreateContext(void*,void*,void*,int*);
void* eglCreatePbufferSurface(void*,void*,int*);
int eglMakeCurrent(void*,void*,void*,void*);
void glGenVertexArrays(int,unsigned*);void glGenBuffers(int,unsigned*);void glBindVertexArray(unsigned);void glBindBuffer(unsigned,unsigned);
void glEnableVertexAttribArray(unsigned);void glVertexAttribPointer(unsigned,int,unsigned,unsigned char,int,const void*);
void glBufferData(unsigned,long,const void*,unsigned);void glDrawArrays(unsigned,int,int);
unsigned glCreateShader(unsigned);void glShaderSource(unsigned,int,const char* const*,const int*);
void glCompileShader(unsigned);void glGetShaderiv(unsigned,unsigned,int*);void glGetShaderInfoLog(unsigned,int,int*,char*);
unsigned glCreateProgram();void glAttachShader(unsigned,unsigned);void glLinkProgram(unsigned);
void glGetProgramiv(unsigned,unsigned,int*);void glGetProgramInfoLog(unsigned,int,int*,char*);void glDeleteShader(unsigned);
void glGenTextures(int,unsigned*);void glBindTexture(unsigned,unsigned);void glTexParameteri(unsigned,unsigned,int);
void glTexImage2D(unsigned,int,int,int,int,int,unsigned,unsigned,const void*);
void glViewport(int,int,int,int);void glEnable(unsigned);void glDisable(unsigned);
void glClearColor(float,float,float,float);void glClear(unsigned);void glUseProgram(unsigned);
int glGetUniformLocation(unsigned,const char*);void glUniform1i(int,int);void glUniform3f(int,float,float,float);void glUniform2f(int,float,float);
void glTexStorage3D(unsigned,int,unsigned,int,int,int);
void glTexSubImage3D(unsigned,int,int,int,int,int,int,int,unsigned,unsigned,const void*);
void glGenerateMipmap(unsigned);
void glDepthMask(unsigned char);void glBlendFunc(unsigned,unsigned);unsigned glGetError();void glReadPixels(int,int,int,int,unsigned,unsigned,void*);
}
#include "Renderer.h"
int main(int argc,char** argv){
    if(argc<2)return 2;
    int w=argc>2?std::atoi(argv[2]):1560,h=720;
    setenv("EGL_PLATFORM","surfaceless",1);
    void* dsp=eglGetDisplay(nullptr);int n=0;void* conf=nullptr;
    assert(eglInitialize(dsp,nullptr,nullptr));
    int req[]={0x3033,1,0x3040,64,0x3025,24,0x3024,8,0x3023,8,0x3022,8,0x3038};
    assert(eglChooseConfig(dsp,req,&conf,1,&n)&&n);
    int ver[]={0x3098,3,0x3038},size[]={0x3057,w,0x3056,h,0x3038};
    void* surface=eglCreatePbufferSurface(dsp,conf,size);
    void* ctx=eglCreateContext(dsp,conf,nullptr,ver);
    assert(ctx&&surface&&eglMakeCurrent(dsp,surface,surface,ctx));
    Loft::Renderer graphics;Loft::UI ui;ui.preview=1;
    int ids[441],count=0;float adv[441];std::vector<unsigned char> pixels(1024*1024);
    auto font=std::fopen(argv[1],"rb");assert(font);
    assert(std::fread(&count,4,1,font)&&count<=441);
    assert(std::fread(ids,4,count,font)==size_t(count));assert(std::fread(adv,4,count,font)==size_t(count));
    assert(std::fread(pixels.data(),1,pixels.size(),font)==pixels.size());
    std::fclose(font);
    graphics.init(pixels.data(),ids,adv,count);
    if(!graphics.error.empty()){std::fprintf(stderr,"%s\n",graphics.error.c_str());return 3;}
    std::vector<unsigned char> layer(graphics.layerBytes);
    const char* assets=std::getenv("TRAINER_MAPS");
    if(!assets)assets="../demo23/assets";
    for(int i=0;i<graphics.layers;i++){
        FILE* data=std::fopen((std::string(assets)+"/ph"+std::to_string(i)+".bin").c_str(),"rb");assert(data);
        assert(std::fread(layer.data(),1,layer.size(),data)==layer.size());std::fclose(data);
        graphics.loadLayer(i,layer.data());
    }
    ui.setWorld(graphics.staticWorld);ui.resize(w,h);graphics.size(w,h);
    auto snap=[&](const char* name){
        ui.compose();graphics.render(ui);
        std::vector<unsigned char> rgba(size_t(w)*h*4);glReadPixels(0,0,w,h,0x1908,GL_UNSIGNED_BYTE,rgba.data());
        assert(glGetError()==0);
        FILE* f=std::fopen((std::string(name)+".ppm").c_str(),"wb");assert(f);
        std::fprintf(f,"P6\n%d %d\n255\n",w,h);
        for(int y=h-1;y>=0;y--)for(int x=0;x<w;x++)std::fwrite(&rgba[(y*w+x)*4],1,3,f);
        std::fclose(f);
    };
    ui.open(Loft::Sessions);ui.act(Loft::Town);snap("town-menu");
    ui.act(Loft::Start);snap("town");ui.flipView();snap("town-eye");
    ui.emitPulse();ui.advance(.095f);snap("town-hit");
    ui.start(Loft::Still,0);
    ui.switchTo(3);ui.advance(.21f);ui.advance(.21f);snap("s5");
    ui.switchTo(4);ui.advance(.21f);ui.advance(.21f);snap("r8");
    ui.zoom=true;ui.advance(.24f);ui.advance(.24f);snap("r8-sight");ui.zoom=false;
    ui.open(Loft::Loadout);snap("table");ui.back();
    ui.act(Loft::FlyStart);ui.act(Loft::FlyOver);snap("town-high");
    ui.act(Loft::FlyExit);ui.cfg.third=1;ui.start(Loft::Mixed,0);
    ui.yaw=-.91f;ui.forward=1;ui.advance(.21f);snap("town-run");
    ui.jump();ui.advance(.216f);snap("town-jump");
    ui.cfg.gear=0;ui.cfg.site=0;ui.start(Loft::Still,0);snap("ref");
    ui.emitPulse();ui.advance(.14f);snap("pop");
    ui.start(Loft::Still,0);ui.clock=6;ui.act(Loft::FlyStart);snap("fly");ui.act(Loft::FlyOver);snap("aerial");
    ui.act(Loft::FlyExit);ui.act(Loft::ShowPlayer);ui.act(Loft::SkinB);snap("skin2");
    ui.act(Loft::ShowZoom);snap("close2");ui.act(Loft::ShowReturn);snap("sandback");
    ui.act(Loft::SkinA);ui.clock=6;snap("third");ui.act(Loft::ShowPlayer);snap("front");ui.orbit=-.21f;snap("back");ui.orbit=-1.56f;snap("side");
    ui.orbit=2.47f;ui.inspectionZoom=1;snap("inspect");ui.act(Loft::ShowReturn);ui.duck=true;ui.advance(.25f);snap("duck");ui.start(Loft::Still,0);
    ui.clock=6;ui.emitPulse();ui.advance(.014f);snap("active");ui.advance(.19f);
    ui.switchTo(1);ui.advance(.25f);ui.advance(.21f);ui.emitPulse();ui.advance(.01f);snap("third-ak");
    ui.switchTo(0);ui.start(Loft::Still,0);
    ui.flipView();ui.clock=0;
    snap("loft");ui.clock=5;snap("clean");ui.open(Loft::Options);snap("options");ui.open(Loft::Edit);snap("edit");
    ui.open(Loft::Loadout);snap("loadout");ui.open(Loft::Sessions);snap("sessions");
    ui.start(Loft::Strafe,30);ui.switchTo(1);ui.advance(.25f);ui.advance(.25f);ui.yaw=.32f;snap("strafe");
    ui.switchTo(2);ui.advance(.25f);ui.advance(.25f);ui.yaw=-.30f;snap("pistol");
    ui.zoom=true;ui.yaw=0;ui.advance(.25f);snap("zoom");ui.switchTo(0);ui.zoom=true;ui.advance(.25f);ui.advance(.25f);snap("scope");ui.finish();snap("results");
    ui.start(Loft::Still,0);
    for(int k=0;k<10;k++){
        ui.pitch=0;ui.yaw=0;
        if(k>0){ui.yaw=std::sin(k*1.52f)*.033f;ui.pitch=std::cos(k*1.21f)*.033f;}
        ui.emitPulse();for(int j=0;j<5;j++)ui.advance(.24f);
    }
    ui.zoom=true;ui.yaw=0;ui.pitch=0;ui.advance(.25f);ui.advance(.25f);snap("marks");
    ui.start(Loft::Still,0);ui.pos={366,143,0};ui.pitch=.02f;ui.yaw=-.32f;
    for(int k=0;k<12;k++){ui.pitch=.02f+std::cos(1.432f*k)*.022f;ui.yaw=-.445f+std::sin(1.9f*k)*.043f;ui.emitPulse();ui.advance(.25f);}
    ui.zoom=true;ui.pitch=.02f;ui.yaw=-.431f;ui.advance(.25f);snap("wall");
    ui.start(Loft::Still,0);ui.clock=5;ui.emitPulse();ui.advance(.014f);snap("flash");ui.advance(.07f);snap("smoke");
    ui.start(Loft::Still,0);ui.pitch=-.42f;ui.emitPulse();ui.advance(.083f);snap("dust");
    ui.start(Loft::Still,0);ui.zoom=true;ui.advance(.25f);ui.advance(.25f);ui.emitPulse();ui.advance(.016f);snap("scope-fire");
    ui.switchTo(2);ui.start(Loft::Still,0);ui.emitPulse();ui.advance(.008f);snap("side-fire");
    ui.switchTo(1);ui.start(Loft::Still,0);ui.firing=true;ui.emitPulse();
    for(int i=0;i<6;i++)ui.advance(.168f);
    snap("ak-fire");
    ui.releaseAll();ui.cfg.third=1;ui.cfg.gear=0;ui.start(Loft::Still,0);
    ui.act(Loft::ChooseMode);ui.act(Loft::Studio);snap("scene-menu");ui.act(Loft::Start);ui.clock=5;snap("studio");
    ui.flipView();ui.switchTo(1);ui.advance(.22f);ui.advance(.22f);snap("studio-ak");
    ui.act(Loft::FlyStart);ui.act(Loft::FlyOver);snap("studio-high");
    ui.act(Loft::FlyExit);ui.act(Loft::ShowPlayer);ui.act(Loft::ShowZoom);
    for(int i=0;i<Loft::OutfitCount;i++){ui.act(Loft::SuitAt+i);ui.orbit=2.52f;snap(("outfit"+std::to_string(i)).c_str());}
    ui.act(Loft::ShowReturn);ui.act(Loft::ChooseMode);ui.act(Loft::Yard);ui.act(Loft::Start);ui.clock=6;
    snap("restored");
    ui.cfg.site=2;ui.cfg.skinId=2;ui.cfg.third=1;ui.cfg.gear=5;ui.start(Loft::Mixed,0);
    auto stick=ui.area(Loft::Stick);
    ui.stickAt(stick.x,stick.y-stick.r);ui.advance(.25f);ui.advance(.14f);snap("sprint");
    ui.stanceTap(1);ui.advance(.12f);ui.stanceTap(1.19);ui.advance(.21f);snap("slide");
    ui.screen=Loft::Flight;ui.cleanView=true;ui.flightYaw=1.47f;ui.flightPitch=-.132f;
    ui.flightEye=ui.pos+Loft::V{12,-176,66};snap("profile-slide");
    ui.start(Loft::Mixed,0);ui.launchFlight();ui.cleanView=true;
    ui.flightYaw=.11f;ui.flightPitch=-.14f;ui.flightEye=ui.crowd[0].p+Loft::V{-202,-22,129};snap("npc");
    ui.cfg.third=0;
    for(int gear:{5,6}){
        ui.cfg.gear=gear;ui.start(Loft::Mixed,0);ui.clock=10;snap(gear==5?"b3":"l6");
        ui.zoom=true;ui.advance(.24f);ui.advance(.24f);snap(gear==5?"b3-ads":"l6-ads");
        ui.act(Loft::ShowPlayer);ui.orbit=2.34f;ui.inspectionZoom=1;snap(gear==5?"b3-detail":"l6-detail");
    }
    ui.cfg.gear=0;ui.cfg.site=0;ui.cfg.third=0;ui.start(Loft::Still,0);
    for(int gear=0;gear<Loft::equipmentCount;gear++){
        ui.cfg.gear=gear;ui.cfg.third=0;ui.start(Loft::Still,0);ui.clock=6;ui.cells--;ui.reload();
        for(int t:{14,29,45,57,73,84}){
            ui.refill=(1-t*.01f)*ui.gun().fill;
            snap(("reload"+std::to_string(gear)+"-"+std::to_string(t)).c_str());
        }
        ui.refill=ui.gun().fill*.41f;ui.screen=Loft::Flight;ui.cleanView=true;
        ui.flightYaw=1.74f;ui.flightPitch=-.07f;ui.flightEye={53,-144,141};
        snap(("exchange"+std::to_string(gear)).c_str());
    }
    ui.screen=Loft::Live;ui.cfg.gear=0;ui.cfg.third=0;ui.start(Loft::Still,0);
    ui.firing=true;ui.emitPulse();
    for(int i=0;i<8;i++)ui.advance(.239f);
    ui.firing=false;ui.advance(.25f);ui.launchFlight();ui.cleanView=true;
    ui.flightEye={7,52,42};ui.flightYaw=1.24f;ui.flightPitch=-.47f;snap("shells");
    ui.cfg.rate=5;ui.cfg.quality=2;ui.open(Loft::Options);snap("high-rate");
    std::puts("GLES frames OK");
}
