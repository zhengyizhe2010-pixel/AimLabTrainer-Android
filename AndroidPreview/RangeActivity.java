package com.aimlab.trainer.surf;

import android.app.Activity;
import android.view.Gravity;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.app.AlertDialog;
import android.content.SharedPreferences;
import android.content.res.AssetFileDescriptor;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.media.AudioAttributes;
import android.media.SoundPool;
import android.opengl.GLSurfaceView;
import android.os.Build;
import android.os.Bundle;
import android.util.Base64;
import android.view.Choreographer;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.View;
import android.view.WindowManager;
import java.io.IOException;
import java.nio.ByteBuffer;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public final class RangeActivity extends Activity implements GLSurfaceView.Renderer, Choreographer.FrameCallback {
    static { System.loadLibrary("loft"); }
    private static native long create(byte[] profile);
    private static native void dispose(long handle);
    private static native boolean initGL(long handle, ByteBuffer pixels, int[] codepoints, float[] advances,android.content.res.AssetManager assets);
    private static native void resizeGL(long handle, int w, int h);
    private static native void input(long handle, int id, int event, float u, float v, long eventMs);
    private static native int drawFrame(long handle, float delta);
    private static native int waterAudio(long handle);
    private static native byte[] changes(long handle);

    private GLSurfaceView view;
    private LinearLayout loading;
    private int framesReady=0;
    private void loadingLine(String title,int size,int color) {
        TextView line=new TextView(this);
        line.setText(title);
        line.setTextSize(size);
        line.setTextColor(color);
        line.setGravity(Gravity.CENTER);
        line.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));
        int pad=Math.round(getResources().getDisplayMetrics().density*6);
        line.setPadding(pad,pad,pad,pad);
        loading.addView(line);
    }
    private SharedPreferences prefs;
    private SoundPool audio;
    private final int[] effects = new int[31];
    private int surfaceLoop;
    private float surfLevel;
    private int m4Take,akTake;
    private long game;
    private long previous;
    private long due;
    private boolean running;
    private boolean ready;
    private volatile int target = 60, quality = 2;
    private final java.util.Random variation = new java.util.Random();
    private int appliedRate, appliedQ = -1, screenW, screenH;
    private int activeCap, pressure, headroom, scaleStep;
    private volatile int drawn;
    private int firstFrame;
    private long windowStart;
    private boolean refit;
    // Measure frames completed on the GL thread, never just vsync callbacks.
    // All presets adapt to delivered frames. A fast downshift and a slower
    // recovery keep short map transitions from repeatedly resizing the surface.
    private void adjustResolution(long now, int h) {
        if (windowStart==0) {windowStart=now;firstFrame=drawn;return;}
        if (h<720 || now-windowStart<1_500_000_000L) return;
        float delivered=(drawn-firstFrame)*1e9f/(now-windowStart);
        firstFrame=drawn;windowStart=now;
        float refresh=view.getDisplay()!=null?view.getDisplay().getRefreshRate():target;
        float expected=Math.min(target,refresh>1?refresh:target);
        if(expected<24)return;
        pressure=delivered<expected*.91f?pressure+1:0;
        headroom=delivered>expected*.985f?headroom+1:0;
        if (pressure>=2 && scaleStep<(quality==2 ? 3 : 2)){scaleStep++;refit=true;}
        else if (headroom>=7 && scaleStep>0){scaleStep--;refit=true;}
        if (refit){pressure=headroom=0;windowStart=0;}
    }

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        fullscreen();
        prefs = getSharedPreferences("loft2", MODE_PRIVATE);
        byte[] data = null;
        try { data = Base64.decode(prefs.getString("profile", ""), Base64.NO_WRAP); }
        catch (IllegalArgumentException ignored) { }
        game = create(data);
        AudioAttributes attrs = new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME)
                .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build();
        audio = new SoundPool.Builder().setMaxStreams(24).setAudioAttributes(attrs).build();
        for (int i = 0; i < effects.length; ++i) {
            try (AssetFileDescriptor afd = getAssets().openFd(i + ".wav")) {
                effects[i] = audio.load(afd, 1);
            } catch (IOException ignored) { }
        }
        view = new GLSurfaceView(this);
        view.setEGLContextClientVersion(3);
        view.setEGLConfigChooser(8,8,8,0,24,0);
        view.setRenderer(this);
        view.setRenderMode(GLSurfaceView.RENDERMODE_WHEN_DIRTY);
        view.setOnTouchListener((v,e) -> {
            int action = e.getActionMasked();
            if (action == MotionEvent.ACTION_CANCEL) {
                view.queueEvent(() -> input(game,0,3,0,0,0));
                return true;
            }
            int event;
            if (action == MotionEvent.ACTION_DOWN || action == MotionEvent.ACTION_POINTER_DOWN) event = 0;
            else if (action == MotionEvent.ACTION_MOVE) event = 1;
            else if (action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_POINTER_UP) event = 2;
            else return true;
            for (int i = 0; i < e.getPointerCount(); ++i) {
                if (event != 1 && i != e.getActionIndex()) continue;
                int id = e.getPointerId(i);
                float x = e.getX(i) / Math.max(1, v.getWidth());
                float y = e.getY(i) / Math.max(1, v.getHeight());
                long stamp=e.getEventTime();
                view.queueEvent(() -> input(game,id,event,x,y,stamp));
            }
            return true;
        });
        FrameLayout stage=new FrameLayout(this);
        stage.addView(view);
        loading=new LinearLayout(this);
        loading.setOrientation(LinearLayout.VERTICAL);
        loading.setGravity(Gravity.CENTER);
        loading.setBackgroundColor(0xff0e1d28);
        loading.setClickable(true);
        loadingLine("A I M L A B     /     3.20",15,0xff6cede0);
        loadingLine("潮汐岛",32,0xfff9f7ee);
        loadingLine("正在载入场景…",15,0xffb9c9d0);
        stage.addView(loading,FrameLayout.LayoutParams.MATCH_PARENT,FrameLayout.LayoutParams.MATCH_PARENT);
        setContentView(stage);
    }

    private void fullscreen() {
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN |
                View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_STABLE |
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION |
                View.SYSTEM_UI_FLAG_HIDE_NAVIGATION);
    }
    @Override public void onWindowFocusChanged(boolean focused){
        super.onWindowFocusChanged(focused);
        if (focused) fullscreen();
        else if (view != null && running) view.queueEvent(() -> input(game,0,4,0,0,0));
    }
    @Override public void onBackPressed() { view.queueEvent(() -> input(game,0,5,0,0,0)); }
    @Override protected void onResume() {
        super.onResume(); running = true; due = 0; appliedRate = 0; windowStart=0;
        view.onResume();
        Choreographer.getInstance().postFrameCallback(this);
    }
    private void save() {
        byte[] bytes = changes(game);
        if (bytes != null) prefs.edit().putString("profile",Base64.encodeToString(bytes, Base64.NO_WRAP)).apply();
    }
    @Override protected void onPause() {
        running = false;
        Choreographer.getInstance().removeFrameCallback(this);
        view.queueEvent(() -> { input(game,0,4,0,0,0); stopSea(); save(); previous=0; });
        view.onPause();
        super.onPause();
    }
    @Override protected void onDestroy() {
        super.onDestroy();
        audio.release(); dispose(game); game = 0;
    }
    @Override public void doFrame(long now) {
        if (!running) return;
        int w = view.getWidth(), h = view.getHeight();
        if (quality!=appliedQ || activeCap!=target || w!=screenW || h!=screenH){
            scaleStep=0;pressure=0;headroom=0;windowStart=0;refit=true;
        }else adjustResolution(now,h);
        if (w>0 && h>0 && refit){
            refit=false;appliedQ=quality;screenW=w;screenH=h;activeCap=target;
            float base=appliedQ==0?.69f:appliedQ==1?.86f:1f;
            float floor=appliedQ==0?540f:appliedQ==1?720f:900f;
            float scale=Math.min(1f,Math.max(floor/h,base-.075f*scaleStep));
            view.getHolder().setFixedSize(Math.round(w*scale),Math.round(h*scale));
            appliedRate=0;
        }
        if (target != appliedRate && view.getHolder().getSurface().isValid()) {
            appliedRate=target; due=0;
            WindowManager.LayoutParams lp=getWindow().getAttributes();
            float preferred=appliedRate>=90?appliedRate:0;
            if (lp.preferredRefreshRate!=preferred) {
                lp.preferredRefreshRate=preferred;getWindow().setAttributes(lp);
            }
            if (Build.VERSION.SDK_INT >= 30) {
                try { view.getHolder().getSurface().setFrameRate(appliedRate, Surface.FRAME_RATE_COMPATIBILITY_DEFAULT); }
                catch (IllegalArgumentException | IllegalStateException ignored) { }
            }
        }
        // Keep the fractional cadence on panels that are not exact multiples
        // of the selected cap, even after a single late callback.
        long period = Math.round(1_000_000_000.0 / target);
        if (now + 900_000L >= due) {
            view.requestRender();
            if(due==0 || now-due>period*4)due=now;
            due+=period;
            if(due<=now)due+=period;
        }
        Choreographer.getInstance().postFrameCallback(this);
    }
    @Override public void onSurfaceCreated(GL10 gl, EGLConfig config) {
        previous = 0;
        int[] codes = Glyphs.LIST;
        float[] advances = new float[codes.length];
        Bitmap atlas = Bitmap.createBitmap(1024,1024,Bitmap.Config.ALPHA_8);
        Canvas canvas = new Canvas(atlas);
        Paint pen = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.SUBPIXEL_TEXT_FLAG);
        pen.setColor(Color.WHITE); pen.setTextSize(36);
        pen.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));
        pen.setTextAlign(Paint.Align.CENTER);
        float baseline = 24 - (pen.ascent()+pen.descent())/2;
        for (int i = 0; i < codes.length; i++){
            String s = new String(Character.toChars(codes[i]));
            advances[i] = pen.measureText(s);
            canvas.drawText(s,(i%21)*48+24,(i/21)*48+baseline,pen);
        }
        ByteBuffer buffer = ByteBuffer.allocateDirect(atlas.getByteCount());
        atlas.copyPixelsToBuffer(buffer); buffer.rewind(); atlas.recycle();
        ready = initGL(game,buffer,codes,advances,getAssets());
        if (!ready) runOnUiThread(() -> {
            if (!isFinishing() && !isDestroyed())
                new AlertDialog.Builder(this).setTitle("图形初始化失败").setMessage("本机未能启动 OpenGL ES 3.0。")
                    .setPositiveButton("关闭",(d,b) -> finish()).setCancelable(false).show();
        });
    }
    @Override public void onSurfaceChanged(GL10 gl,int width,int height){ resizeGL(game,width,height); }
    private void stopSea(){
        if(surfaceLoop!=0)audio.stop(surfaceLoop);
        surfaceLoop=0;surfLevel=0f;
    }
    private void mixSea(int flags,float dt){
        if((flags&1)!=0)audio.play(effects[23],.69f,.69f,2,0,1f);
        if((flags&2)!=0)audio.play(effects[24],.46f,.46f,1,0,1f);
        if((flags&128)==0){stopSea();return;}
        boolean fast=(flags&64)!=0;
        float goal=(flags&32)==0?.084f:fast?.22f:.144f;
        surfLevel+=(goal-surfLevel)*Math.min(1,Math.max(0,dt)*7.5f);
        if(surfaceLoop==0)surfaceLoop=audio.play(effects[29],surfLevel,surfLevel,2,-1,1f);
        else audio.setVolume(surfaceLoop,surfLevel,surfLevel);
        for(int side=0;side<2;++side)if((flags&(4<<side))!=0){
            boolean left=(side==0)==fast;
            float level=fast?.59f:.41f;
            audio.play(effects[(fast?27:25)+side],level*(left?1f:.62f),
                level*(left?.62f:1f),1,0,.96f+variation.nextFloat()*.08f);
        }
        if((flags&16)!=0)audio.play(effects[30],.19f,.19f,0,0,.94f+.12f*variation.nextFloat());
    }
    @Override public void onDrawFrame(GL10 gl){
        if (!ready) return;
        long now = System.nanoTime();
        float dt = previous==0 ? 0f : (now-previous)*1e-9f; previous=now;
        int info=drawFrame(game,dt);drawn++;
        // One completed buffer swap before dismissing the loading screen.
        if (framesReady<2 && ++framesReady==2) {
            runOnUiThread(() -> {
                loading.setVisibility(View.GONE);
                android.util.Log.i("AimLab","COURTYARD_READY");
            });
        }
        int nextQ=(info>>>8)&3, nextRate=(info>>>16)&255;
        if(quality!=nextQ)quality=nextQ;
        if(target!=nextRate)target=nextRate;
        boolean interior=(info & (1<<24))!=0;
        mixSea((info & (1<<25))==0?0:waterAudio(game),dt);
        int patrol=(info>>>29)&3;
        if(patrol!=0 && effects[10]!=0){
            float left=patrol==3?.16f:.37f, right=patrol==1?.16f:.37f;
            audio.play(effects[10],left,right,1,0,.93f+variation.nextFloat()*.046f);
            int echo=interior ? 17 : 16+((info>>>13)&3);
            if(effects[echo]!=0)audio.play(effects[echo],left*.37f,right*.37f,0,0,.96f);
        }
        if((info & (1<<27))!=0)audio.play(effects[22],.52f,.52f,1,0,1f);
        if((info & (1<<28))!=0)audio.play(effects[21],.45f,.45f,0,0,1.46f);
        for (int i=0; i<8; i++){
            if ((info & (1<<i))==0) continue;
            int gear=(info>>10)&7;
            int clip=i>=6?8+i:i;
            if(i==0 && gear==2) clip=7;
            if(i==0 && gear>=3) clip=gear==7 ? 20 : gear+7;
            if(i==0 && gear==0) clip=((m4Take++ & 1)==0 ? 0 : 9);
            if(i==0 && gear==1) clip=((akTake++ & 1)==0 ? 6 : 8);
            float level=(i==0 ? (gear==7 ? .88f:gear==1 ? .68f:.77f) : i==6 ? .18f : i==7 ? .58f : .43f);
            float pitch=(i==0 && gear!=7 ? .982f+variation.nextFloat()*.036f : i==6?.9f+variation.nextFloat()*.2f:1f);
            if(i==0 && gear!=2){
                int tail=interior ? 17 : 16+((info>>>13)&3);
                float env=interior?.47f:gear==7?.19f:.32f;
                if(tail<effects.length && effects[tail]!=0)audio.play(effects[tail],env,env,0,0,pitch);
            }
            if (effects[clip]!=0) audio.play(effects[clip],level,level,i==0?2:1,0,pitch);
        }
        save();
    }
}
