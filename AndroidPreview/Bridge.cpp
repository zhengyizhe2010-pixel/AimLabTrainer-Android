#include <jni.h>
#include <android/asset_manager_jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <memory>
#include "Renderer.h"
using namespace Loft;
struct Session {
    UI ui;
    std::unique_ptr<Renderer> gl;
};
#define LOFT(name) Java_com_aimlab_trainer_surf_RangeActivity_##name
static Session& session(jlong handle){return *reinterpret_cast<Session*>(handle);}
extern "C" JNIEXPORT jlong JNICALL LOFT(create)(JNIEnv* env,jclass,jbyteArray saved){
    auto* state=new Session;
    state->ui.preview=1;
    if(saved && (env->GetArrayLength(saved)==jsize(sizeof(Profile)) || env->GetArrayLength(saved)==jsize(offsetof(Profile,townBest)) || env->GetArrayLength(saved)==jsize(offsetof(Profile,isleBest)))){
        jsize bytes=env->GetArrayLength(saved);
        Profile p;
        env->GetByteArrayRegion(saved,0,bytes,reinterpret_cast<jbyte*>(&p));
        state->ui.restore(&p,bytes);
    }
    return reinterpret_cast<jlong>(state);
}
extern "C" JNIEXPORT void JNICALL LOFT(dispose)(JNIEnv*,jclass,jlong h){
    delete reinterpret_cast<Session*>(h);
}
extern "C" JNIEXPORT jboolean JNICALL LOFT(initGL)(JNIEnv* env,jclass,jlong h,jobject bitmap,jintArray ids,jfloatArray widths,jobject assetManager){
    auto& state=session(h);
    int n=env->GetArrayLength(ids);
    if(n>441||n>env->GetArrayLength(widths)||env->GetDirectBufferCapacity(bitmap)<1024*1024)return JNI_FALSE;
    jint chars[441];jfloat adv[441];env->GetIntArrayRegion(ids,0,n,chars);env->GetFloatArrayRegion(widths,0,n,adv);
    state.gl=std::make_unique<Renderer>();
    state.gl->init(static_cast<unsigned char*>(env->GetDirectBufferAddress(bitmap)),chars,adv,n);
    state.ui.setWorld(state.gl->staticWorld);
    AAssetManager* manager=AAssetManager_fromJava(env,assetManager);
    if(!manager)return JNI_FALSE;
    std::vector<uint8_t> pixels(Renderer::layerBytes);
    for(int layer=0;layer<Renderer::layers;layer++){
        std::string filename="ph"+std::to_string(layer)+".bin";
        AAsset* file=AAssetManager_open(manager,filename.c_str(),AASSET_MODE_STREAMING);
        if(!file)return JNI_FALSE;
        size_t bytes=0;
        while(bytes<pixels.size()){
            int read=AAsset_read(file,pixels.data()+bytes,pixels.size()-bytes);
            if(read<=0)break;
            bytes+=size_t(read);
        }
        AAsset_close(file);
        if(bytes!=pixels.size())return JNI_FALSE;
        state.gl->loadLayer(layer,pixels.data());
    }
    if(!state.gl->error.empty()){
        __android_log_print(ANDROID_LOG_ERROR,"AimLab","GL: %s",state.gl->error.c_str());
        return JNI_FALSE;
    }
    return glGetError()==GL_NO_ERROR?JNI_TRUE:JNI_FALSE;
}
extern "C" JNIEXPORT void JNICALL LOFT(resizeGL)(JNIEnv*,jclass,jlong h,jint w,jint height){
    auto& state=session(h);state.ui.resize(w,height);if(state.gl)state.gl->size(w,height);
}
extern "C" JNIEXPORT void JNICALL LOFT(input)(JNIEnv*,jclass,jlong h,jint id,jint type,jfloat u,jfloat v,jlong eventMs){
    UI& game=session(h).ui;
    if(type==4)game.background();
    else if(type==5)game.back();
    else game.touch(id,type,u*game.width*game.unit,v*game.height*game.unit,eventMs*.001);
}
extern "C" JNIEXPORT jint JNICALL LOFT(drawFrame)(JNIEnv*,jclass,jlong h,jfloat delta){
    auto& s=session(h);UI& game=s.ui;
    game.frame(delta);
    if(s.gl)s.gl->render(game);
    int packed=(fpsLimit(game.cfg.rate)<<16)|(game.cfg.site<<13)|(game.cfg.gear<<10)|(game.cfg.quality<<8)|game.sounds;
    // Preserve the original 8 event bits. The upper byte holds environment
    // cues, with one edge per stroke even on a high refresh display.
    if(game.inside()) packed|=1<<24;
    if(game.cfg.sound){
        packed|=(game.shotPan&3)<<29;
        if(game.screen==Live&&game.island()&&(game.swimming||game.waterPending))packed|=1<<25;
        if(game.tookHit)packed|=1<<27;
        if((game.sounds&Emit) && game.lastFX().material==27)packed|=1<<28;
    }
    if((packed&(1<<25))==0)game.waterPending=0;
    game.splash=game.tookHit=false;
    game.shotPan=0;game.sounds=0;
    return packed;
}
extern "C" JNIEXPORT jint JNICALL LOFT(waterAudio)(JNIEnv*,jclass,jlong h){
    return static_cast<jint>(session(h).ui.drainSea());
}
extern "C" JNIEXPORT jbyteArray JNICALL LOFT(changes)(JNIEnv* env,jclass,jlong h){
    UI& game=session(h).ui;if(!game.dirty)return nullptr;
    jbyteArray result=env->NewByteArray(sizeof(Profile));
    if(result){
        env->SetByteArrayRegion(result,0,sizeof(Profile),reinterpret_cast<const jbyte*>(&game.cfg));
        game.dirty=false;
    }
    return result;
}
