#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <memory>
#include "Renderer.h"
using namespace Loft;
struct Session {
    UI ui;
    std::unique_ptr<Renderer> gl;
};
#define LOFT(name) Java_com_aimlab_trainer_courtyardfx_RangeActivity_##name
static Session& session(jlong handle){return *reinterpret_cast<Session*>(handle);}
extern "C" JNIEXPORT jlong JNICALL LOFT(create)(JNIEnv* env,jclass,jbyteArray saved){
    auto* state=new Session;
    state->ui.preview=1;
    if(saved && env->GetArrayLength(saved)==jsize(sizeof(Profile))){
        Profile p;
        env->GetByteArrayRegion(saved,0,sizeof p,reinterpret_cast<jbyte*>(&p));
        state->ui.restore(&p,sizeof p);
    }
    return reinterpret_cast<jlong>(state);
}
extern "C" JNIEXPORT void JNICALL LOFT(dispose)(JNIEnv*,jclass,jlong h){
    delete reinterpret_cast<Session*>(h);
}
extern "C" JNIEXPORT jboolean JNICALL LOFT(initGL)(JNIEnv* env,jclass,jlong h,jobject bitmap,jintArray ids,jfloatArray widths){
    auto& state=session(h);
    int n=env->GetArrayLength(ids);
    if(n>441||n>env->GetArrayLength(widths)||env->GetDirectBufferCapacity(bitmap)<1024*1024)return JNI_FALSE;
    jint chars[441];jfloat adv[441];env->GetIntArrayRegion(ids,0,n,chars);env->GetFloatArrayRegion(widths,0,n,adv);
    state.gl=std::make_unique<Renderer>();
    state.gl->init(static_cast<unsigned char*>(env->GetDirectBufferAddress(bitmap)),chars,adv,n);
    state.ui.setWorld(state.gl->staticWorld);
    if(!state.gl->error.empty()){
        __android_log_print(ANDROID_LOG_ERROR,"AimLab","GL: %s",state.gl->error.c_str());
        return JNI_FALSE;
    }
    return glGetError()==GL_NO_ERROR?JNI_TRUE:JNI_FALSE;
}
extern "C" JNIEXPORT void JNICALL LOFT(resizeGL)(JNIEnv*,jclass,jlong h,jint w,jint height){
    auto& state=session(h);state.ui.resize(w,height);if(state.gl)state.gl->size(w,height);
}
extern "C" JNIEXPORT void JNICALL LOFT(input)(JNIEnv*,jclass,jlong h,jint id,jint type,jfloat u,jfloat v){
    UI& game=session(h).ui;
    if(type==4)game.background();
    else if(type==5)game.back();
    else game.touch(id,type,u*game.width*game.unit,v*game.height*game.unit);
}
extern "C" JNIEXPORT jint JNICALL LOFT(drawFrame)(JNIEnv*,jclass,jlong h,jfloat delta){
    auto& s=session(h);UI& game=s.ui;
    game.frame(delta);
    if(s.gl)s.gl->render(game);
    int packed=(fpsLimit(game.cfg.rate)<<16)|(game.cfg.gear<<10)|(game.cfg.quality<<8)|game.sounds;
    game.sounds=0;
    return packed;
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
