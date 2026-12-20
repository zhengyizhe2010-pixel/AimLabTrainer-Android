#pragma once
// Original clothed range operator. Profile rings define contiguous curved
// surfaces, with fabric gathers displaced along the local bone. No mesh downloads.
#include <array>
#include <initializer_list>
namespace Loft {
struct OperatorBody {
    Scene& m;
    const Course& c;
    const bool inspection;
    Axes yaw;
    V origin;
    float crouch,gait,travel,air;
    static constexpr uint32_t shirt=Fabric|0x364655,shirtFold=Fabric|0x22313d,
        pants=Fabric|0x343f49,kneePad=Rubber|0x343937,boot=Leather|0x332b23,
        web=Fabric|0x696751,trim=Fabric|0x8e886d,bag=Fabric|0x525542,
        edge=Fabric|0x313629,carbon=Rubber|0x151c21,rubber=Rubber|0x272b29,
        helmet=Fabric|0x666651,metal=Steel|0x454a4b,band=Leather|0x5d4733;
    OperatorBody(Scene& out,const Course& game):m(out),c(game),inspection(c.screen==Inspect),
        yaw(Axes::rotation(c.bodyYaw())),origin(c.base()),crouch(inspection?0:c.crouch),
        gait(c.walk),travel(inspection?0:c.speed),air(inspection?0:cap(c.lift/39.f,0,1)){}
    V toLocal(V w)const{V p=w-origin;return {yaw.f.dot(p),yaw.r.dot(p),yaw.u.dot(p)};}
    static float len(V p){return std::sqrt(p.dot(p));}
    static V unit(V p){return Scene::unitV(p);}
    static V bend(V a,V b,V pole,float reach){
        V d=b-a,u=unit(d),v=unit(pole-u*pole.dot(u));
        return (a+b)*.5f+v*std::sqrt(std::max(.01f,reach*reach-d.dot(d)*.25f));
    }
    struct Ring{float z,x,y,dx=0,dy=0;};
    void skin(V base,Axes frame,uint32_t tint,std::initializer_list<Ring> rings,
              float square=1,float cloth=0,int seg=16){
        if(!inspection&&c.cfg.rate>=3)seg=std::max(10,seg*3/4);
        std::array<V,32> around[20];
        std::array<SurfaceVertex,32> prev{},now{};
        int count=0;
        const V world=m.root+m.frame.apply(base);const Axes orient=m.frame.local(frame);
        // Every section in a sleeve shares its perimeter and fold harmonics.
        float X[32],Y[32],s2[32],c2[32],s3[32],c3[32],s5[32],c5[32];
        for(int i=0;i<seg;i++){
            float a=i*Tau/seg,x=std::cos(a),y=std::sin(a);
            X[i]=square==1?x:std::copysign(std::pow(std::abs(x),square),x);
            Y[i]=square==1?y:std::copysign(std::pow(std::abs(y),square),y);
            s2[i]=2*x*y;c2[i]=x*x-y*y;
            s3[i]=s2[i]*x+c2[i]*y;c3[i]=c2[i]*x-s2[i]*y;
            s5[i]=s3[i]*c2[i]+c3[i]*s2[i];c5[i]=c3[i]*c2[i]-s3[i]*s2[i];
        }
        for(auto p:rings){
            if(cloth==0){
                for(int i=0;i<seg;i++)
                    around[count][i]=world+orient.apply({p.dx+p.x*X[i],p.dy+p.y*Y[i],p.z});
                ++count;
                continue;
            }
            float a=.27f*p.z,b=.32f*p.z,e=.17f*p.z,f=.2f*p.z;
            const float ca=std::cos(a),sa=std::sin(a),cb=std::cos(b),sb=std::sin(b),
                        ce=std::cos(e),se=std::sin(e),cf=std::cos(f),sf=std::sin(f);
            for(int i=0;i<seg;i++){
                float x=X[i],y=Y[i];
                float warp=cloth*(.035f*(s5[i]*ca+c5[i]*sa)+.029f*(c3[i]*cb+s3[i]*sb));
                float dz=cloth*(.63f*(s2[i]*ce+c2[i]*se)+.57f*(c3[i]*cf+s3[i]*sf));
                around[count][i]=world+orient.apply({p.dx+p.x*x*(1+warp),p.dy+p.y*y*(1+warp),p.z+dz});
            }
            ++count;
        }
        for(int j=0;j<count;j++){
            for(int i=0;i<seg;i++){
                V cross=around[j][(i+1)%seg]-around[j][(i+seg-1)%seg];
                V delta=around[std::min(count-1,j+1)][i]-around[std::max(0,j-1)][i];
                V n=unit(cross.cross(delta));
                now[i]={around[j][i],n,tint};
            }
            if(j)for(int i=0;i<seg;i++){
                int k=(i+1)%seg;
                m.triangles.insert(m.triangles.end(),{prev[i],prev[k],now[k],prev[i],now[k],now[i]});
            }
            std::swap(prev,now);
        }
    }
    static Axes aligned(V d){
        V up=unit(d),side=unit(up.cross(std::abs(up.x)>.96f?V{0,1,0}:V{1,0,0}));
        return {side.cross(up),side,up};
    }
    void cloth(V from,V to,float width,float depth,uint32_t col,float fullness,float fold=1){
        float l=len(to-from),a=width,b=depth;Axes r=aligned(to-from);
        skin(from,r,col,{{-1,.1f,.1f},{0,.72f*a,.8f*b},{2,a,b},{l*.14f,a*1.08f,b*1.08f},
            {l*.19f,a*.94f,b*.95f},{l*.235f,a*1.04f,b*1.07f},
            {l*.32f,a,b},{l*.54f,a*fullness,b*fullness},{l*.69f,a*fullness*.97f,b*fullness*.94f},
            {l*.74f,a*fullness*1.04f,b*fullness*1.02f},{l*.8f,a*fullness*.88f,b*fullness*.9f},
            {l*.90f,a*fullness*.96f,b*fullness*.96f},{l,a*fullness*.73f,b*fullness*.71f},{l+1,.1f,.1f}},.735f,fold);
    }
    void pad(V p,float w,float d,float h,uint32_t tint,Axes r={}){
        float a=w*.5f,b=d*.5f,l=h*.5f;
        skin(p,r,tint,{{-l,.1f,.1f},{-l*.96f,.81f*a,.81f*b},{-l*.8f,a,b},
           {l*.75f,a,b},{l*.94f,.87f*a,.87f*b},{l,.1f,.1f}},.37f,0,12);
    }
    void legs(float s,V hip,V direction){
        const float glide=inspection?0:c.slideMix,run=inspection?0:c.gaitPace;
        float moving=inspection?0:cap(len(c.velocity)/215,0,1)*(1-air)*(1-glide);
        StepPose phase(gait,s,run,39+5*run-12*crouch);
        float liftFoot=phase.rise*moving;
        float reach=phase.fore*moving;
        V ankle={s*(-5.8f+4.74f*moving)+4*crouch+air*(s>0?-21.f:12.f),
            s*(13.f+6*crouch-2.8f*moving),10+liftFoot+air*(s>0?15:5)};
        ankle=ankle+direction*reach;
        // Offset the crossing foot during lateral travel.
        ankle.y+=s*std::abs(direction.y)*moving*(10+liftFoot*.24f)-direction.y*reach*.59f;
        ankle.x+=s*direction.y*moving*9;
        V knee=bend(hip,ankle,{1,.25f*s,.08f},44.f);
        // One heel leads, the other folds under the raised knee. Blend in local
        // joint space so reversing a strafe never drags a boot through the floor.
        ankle=ankle*(1-glide)+(s>0?V{76,15,12}:V{22,-28,10})*glide;
        knee=knee*(1-glide)+(s>0?V{39,19,31}:V{18,-26,54})*glide;
        Axes bootDir=Axes::rotation(s*(.134f+glide*.26f-.074f*moving),phase.tilt*moving+(s>0?.97f:.26f)*glide,-.38f*glide);
        skin(ankle,bootDir,carbon,{{-9.9f,.01f,.02f,6},{-9.85f,14.7f,6.04f,6},
             {-7.4f,14.9f,6.35f,6},{-6.8f,14.4f,6.3f,6},{-6.1f,.1f,.1f,6}},.57f);
        skin(ankle,bootDir,boot,{{-7.1f,14.7f,6.36f,6},{-4,14.5f,6.62f,5.8f},{-1,13.7f,6.14f,5.7f},
             {1,10,5.7f,2.6f},{4.1f,7.18f,5.5f,.4f},{8.3f,7,5.67f,0},{11,6.8f,5.97f,0}},.74f,.14f);
        for(int j=0;j<5;j++)m.rod(ankle+bootDir.apply({13.f-1.72f*j,-4,-.63f+j*1.59f}),
            ankle+bootDir.apply({13.f-1.72f*j,4,-.63f+j*1.59f}),.79f,carbon);
        cloth(ankle+V{0,0,7},knee,7.1f,6.11f,pants,1.29f);
        cloth(knee-V{0,0,2},hip+V{0,0,4},9.04f,8.02f,pants,1.26f);
        V upper=unit(hip-knee),lower=unit(knee-ankle);
        V front=unit((lower+upper).cross({0,-1,0}));
        Axes kneeDir=aligned(upper+lower);
        m.rod(knee-upper*1.f,knee+upper*2,18,kneePad);
        for(int i=0;i<2;i++){
            V where=knee+(i?upper*10.f:lower*-9.f);
            m.tube(where,i?20.51f:17.66f,3.5f,edge,aligned(i?upper:lower));
        }
        pad(knee+front*7,6,13,18,kneePad,kneeDir);
        pad(knee+front*9.62f,2.7f,10.7f,13.24f,metal,kneeDir);
        for(int j=-1;j<=1;j++)m.rod(knee+front*11+kneeDir.apply({0,-3,j*3.1f}),
              knee+front*11+kneeDir.apply({0,3,j*3.1f}),.72f,rubber);
        Axes thigh=aligned(upper);
        V sideFront=unit(thigh.f+thigh.r*(s*.74f));
        V bandA=knee+upper*11+sideFront*9.31f,bandB=knee+upper*32+sideFront*10.68f;
        m.bar(bandA,bandB,.35f,.44f,shirtFold);
        m.bar(bandA+thigh.r*.46f,bandB+thigh.r*.46f,.19f,.22f,trim);
        for(int j=0;j<3;j++){
            V at=ankle+lower*(12+j*2.4f);
            m.bar(at+front*6+V{0,4.33f,0},at+front*7-V{0,4.39f,1.19f},.88f,.93f,shirtFold);
        }
        V pouch=knee+(hip-knee)*.54f+V{0,s*9.8f,0};
        pad(pouch,14.5f,5.4f,16,shirtFold,aligned(upper));
        pad(pouch+V{0,s*1.4f,4.5f},15.3f,5,6,shirt,aligned(upper));
        m.tube(pouch+V{0,4*s,3},1.23f,.71f,metal,Axes::rotation(0,0,Tau/4));
    }
    void arms(float s,V shoulder,V wrist){
        V elbow=bend(shoulder,wrist,{-.27f,s*.69f,-1.16f},30.5f);
        cloth(shoulder,elbow,9.69f,8.8f,shirt,.82f);
        Axes armLine=aligned(shoulder-elbow);
        skin(shoulder,armLine,shirt,{{-10,8,7},{-4,10.3f,8.9f},{2,9.65f,9.2f,-.7f},
            {6,8.6f,8,-1.45f},{8.5f,5.9f,6,-2.2f},{9.2f,.2f,.2f,-2.5f}},.62f,.34f);
        skin(elbow,armLine,shirtFold,{{-8,1,1},{-5,6.6f,6.1f},{1,8.4f,7.7f,-1},
            {5.7f,7.7f,7.84f,-.8f},{8.7f,3,3}},.68f,.56f);
        pad(elbow+armLine.f*-7,4.25f,11.4f,12.6f,kneePad,armLine);
        cloth(elbow,wrist,8.34f,7.64f,shirt,.74f);
        V d=unit(wrist-elbow);
        m.rod(wrist-d*2,wrist+d*1.3f,9.05f,carbon);
        m.rod(wrist-d*4,wrist-d*1.42f,12.89f,web);
        V arm=unit(elbow-shoulder);
        V panel=shoulder+arm*10+V{0,s*7.42f,0};
        Axes orient=aligned(arm*-1.f);
        pad(panel,12,5.12f,13.3f,shirtFold,orient);
        pad(panel+orient.r*(s*2.66f),9.3f,1.2f,7.56f,carbon,orient);
        for(int i=-1;i<=1;i++)
            m.bar(panel+orient.apply({-3,3.29f*s,i*1.68f}),panel+orient.apply({3,3.29f*s,i*1.68f}),
                .6f,.79f,i?0xf4aa46:0xffd184);
        V cuff=wrist-d*4;
        if(s<0){
            m.rod(cuff-d*2,cuff+d*2,13.1f,rubber);
            m.tube(cuff+V{0,-7.12f,0},5.42f,1.31f,metal,Axes::rotation(.03f,.0f,Tau/4));
            m.tube(cuff+V{0,-8.18f,0},4.67f,.61f,0x08212a,Axes::rotation(.03f,.0f,Tau/4));
        }
    }
    void armor(V spine){
        // Ballistic vest, stitched webbing and a radio handset.
        V p=spine;
        skin(p,{},bag,{{-23,9,13},{-21,14,17},{-11,14.6f,18.3f},{3,15.3f,20},
             {12,14.43f,18},{18,11.4f,12},{19,8.55f,10}},.72f,.23f,24);
        for(float s:{-1.f,1.f}){
            V back=p+V{-10.4f,s*12.66f,11};
            m.bar(back,p+V{-5.3f,s*14.6f,20},6.71f,3,trim);
            m.bar(p+V{-6.9f,s*14.6f,19.3f},p+V{6,s*14,19.8f},6.8f,3.5f,web);
            m.bar(p+V{5,s*14,20},p+V{13.9f,s*11.8f,6},6.84f,3.41f,web);
            pad(back,6.8f,7.11f,6.12f,edge);
            m.bar(p+V{-12.2f,s*13.7f,15.4f},p+V{-12.7f,s*13.82f,11.8f},5.1f,2.1f,carbon);
            for(int i=0;i<3;i++){
                auto q=p+V{0,s*18.82f,-4.6f*i-1.1f};
                pad(q,19.3f,3.5f,3,web);
                m.rod(q+V{-8,1.62f*s,-.9f},q+V{8,1.62f*s,-.9f},.3f,trim);
            }
        }
        // Front vest and utility pouches with rounded flaps.
        pad(p+V{13.7f,0,1},5.3f,28,28,web);
        for(int i=-1;i<=1;i++){
            V pocket=p+V{16.f-std::abs(i)*.45f,10.f*i,-8.5f};
            pad(pocket,7.34f,9.75f,17.8f,edge);
            pad(pocket+V{1.86f,0,0},5.67f,9.23f,16.4f,web);
            pad(pocket+V{2.7f,0,5},6.4f,9.3f,6,bag);
            m.bar(pocket+V{6,0,6},pocket+V{6,0,-2},2,.62f,trim);
            m.tube(pocket+V{6.51f,0,-1.2f},1.34f,.37f,rubber,Axes::rotation(0,Tau/4));
        }
        pad(p+V{16,0,8.54f},1.2f,20,7,edge);
        m.bar(p+V{17,-7,9},p+V{17,7,9},.71f,1.03f,0xdfb265);
        // Back plate with low-profile pack and retention straps.
        V panel=p+V{-14.25f,0,-1.4f};
        pad(panel,6,30.4f,33,edge);
        pad(panel+V{-1.2f,0,0},6.84f,29.7f,32.1f,web);
        pad(panel+V{-2.31f,0,-3},8.61f,27.4f,25.4f,bag);
        for(int j=0;j<4;j++){
            float z=-12.65f+j*4.47f;
            V strip=panel+V{-6.3f,0,z};
            pad(strip,2.09f,26.86f,2.93f,web);
            for(int i=-2;i<=2;i++){
                m.rod(strip+V{-1.02f,i*4.73f,-1.21f},strip+V{-1.02f,i*4.73f,1.24f},.29f,edge);
                m.rod(strip+V{-1.1f,i*4.73f-.24f,-1},strip+V{-1.1f,i*4.73f-.24f,1},.16f,trim);
            }
        }
        for(float s:{-1.f,1.f}){
            V strap=panel+V{-7.22f,s*9,0};
            pad(strap,2.04f,3.3f,30,edge);
            pad(strap+V{-.66f,0,4.8f},2.3f,4.21f,5.93f,carbon);
            pad(strap+V{-1.6f,0,4.7f},.92f,2.74f,3.63f,metal);
            pad(strap+V{-.9f,0,-8},1.33f,3.31f,8,web);
        }
        V patch=panel+V{-5.42f,0,10.4f};
        pad(patch,2.31f,14.43f,8.5f,carbon);
        m.digit(patch+V{-1.27f,-2.62f,0},5.93f,outfit(c.cfg.skinId).number/10,0xd7d4b4,false);
        m.digit(patch+V{-1.27f,2.62f,0},5.93f,outfit(c.cfg.skinId).number%10,0xffbb54,false);
        V radio=p+V{-8,18.34f,4};
        pad(radio,10.3f,6.4f,16.64f,rubber);
        V cord=radio+V{2,1,8};
        for(int i=1;i<=14;i++){
            float t=i/14.f;
            V q=radio+V{2.f+10.f*t-3.8f*std::sin(Tau*t*.5f),1-6*t+2.5f*std::sin(Tau*t*.5f),8+20*t+7*std::sin(Tau*t*.5f)};
            m.rod(cord,q,1.38f,carbon);cord=q;
        }
        m.tube(radio+V{-3,0,15.44f},1.28f,17,carbon);
        m.tube(radio+V{1.29f,0,9.63f},2.55f,3.43f,metal);
        for(int i=0;i<6;i++)m.rod(radio+V{-3,3.18f,-3.f+i*1.4f},radio+V{3,3.18f,-3.f+i*1.4f},.67f,carbon);
    }
    void head(V neck){
        m.tube(neck+V{0,0,-2},17,16,shirtFold);
        skin(neck,{},edge,{{-6,9,10},{-5,12,12},{-2.8f,11.55f,11.7f},{-1,12.7f,12},
            {1,11.4f,10.4f},{3,10.02f,10}},1,.88f);
        V save=m.root; Axes old=m.frame;
        if(c.cfg.skinId==1||c.cfg.skinId==2||c.cfg.skinId==4){
            skin(neck,{},shirt,{{-9,11,12},{-7.5f,14.12f,15.5f},{-6,14,15.3f},{-5.14f,12.69f,14.08f},
               {-3.2f,14,14.9f},{-2.73f,13,13.7f},{-1.89f,13.5f,14.43f},{.8f,11,12.67f},{2.37f,10.72f,11.54f}},.9f,1.49f,24);
            cloth(neck+V{.5f,-12,-3},neck+V{11,-11,-21},4.8f,2.4f,shirt,.68f,.94f);
        }
        m.root=m.root+m.frame.apply(neck+V{1,0,.7f});
        m.frame=m.frame.local(Axes::rotation(-.045f-.014f*travel*std::sin(gait),
            c.bodyPitch()*.37f+.074f*travel+.067f*c.sprintMix+.07f*air-.25f*c.reloadLift(),.008f+.018f*travel*std::sin(gait)));
        // Fitted hood, wrap-around amber visor and ear protection.
        skin({}, {},shirtFold,{{-.8f,1,1},{0,6.3f,6,2.35f},{2,9.51f,7.44f,1.4f},{7,10.5f,8.51f,1.04f},
          {10,11.73f,9.42f,.07f},{14,11.5f,9.47f,0},{18,10.87f,9.35f},{22,7,6},{23.5f,.4f,.4f}},.93f,.11f,24);
        pad({8.64f,0,7.7f},8.26f,12.7f,10.2f,rubber,Axes::rotation(0,.21f));
        for(float s:{-1.f,1.f}){
            for(int g=0;g<4;g++)m.rod({12.55f,s*1.31f,4.49f+g*1.24f},{12.12f,s*4.71f,5+g*1.24f},.57f,carbon);
            m.rod({9.33f,s*4.8f,2.4f},{-2,s*9.34f,12},1.76f,band);
            m.oval({-1.1f,s*10.62f,11.31f},{10.33f,6.67f,13.7f},carbon);
            m.oval({-1.01f,s*12.48f,11.35f},{9.61f,5.69f,12.52f},web);
            pad({-1.46f,s*14.67f,11.49f},6.77f,2,8.65f,bag);
            for(float x:{-4.f,2.f}){
                m.rod({x,s*14.68f,12},{x,s*11.36f,21},.8f,metal);
                m.rod({x,s*14.68f,12},{x+1,s*14.68f,10},.88f,carbon);
            }
        }
        skin({0,0,0},{},carbon,{{9.68f,11.65f,10.11f,1.3f},{10.37f,12.17f,10.9f,1.57f},
           {14.79f,12.2f,10.91f,1.27f},{16.17f,11.86f,10.68f,1.14f}},.78f,0,28);
        skin({0,0,0},{},Visor|0xa86818,{{10.62f,9.48f,9.99f,4.28f},{11.25f,9.71f,10.49f,4.57f},
           {14.1f,9.77f,10.46f,4.64f},{15.08f,9.71f,10.2f,4.36f}},.88f,0,32);
        // Flexible goggle frame, hard nose bridge and brow trim.
        for(float s:{-1.f,1.f}){
            m.bar({14.02f,s*1.47f,14.47f},{12.35f,s*7.1f,14.04f},.55f,.65f,metal);
            m.bar({12.35f,s*7.1f,14.04f},{8.06f,s*10.24f,13.5f},.56f,.64f,metal);
            m.bar({13.31f,s*2.27f,10.84f},{10.15f,s*8.93f,10.8f},.57f,.74f,edge);
            m.bar({10.15f,s*8.93f,10.8f},{3.14f,s*11.35f,11.49f},.81f,.93f,edge);
            pad({8.81f,s*8.11f,8.39f},6.5f,2.37f,3.62f,carbon,Axes::rotation(-s*.68f,.22f));
            for(int k=0;k<4;k++)
                m.bar({12.28f,s*(1.6f+.7f*k),7.5f},{11.52f,s*(3.3f+.76f*k),4.81f},.47f,.47f,metal);
        }
        pad({13.65f,0,10.61f},2,3.41f,2.1f,carbon);
        m.rod({0,14,9},{7,13.6f,4.56f},.56f,carbon);m.rod({7,13.6f,4.56f},{14,6,5.7f},.56f,carbon);
        m.oval({14,6,5.7f},{3,5,2.71f},carbon);
        // Overlapping helmet cover and rolled lip.
        skin({-1,0,0},{},helmet,{{14.1f,12.9f,11.48f},{15.1f,14.26f,12.6f},{19.8f,13.59f,12.15f,-.34f},
           {23,12.74f,11.58f,-.72f},{25,10.99f,10.3f,-.86f},{27,8.57f,8.68f,-1},
           {27.6f,8.04f,7.52f,-1.23f},{28.33f,5.9f,5.15f,-1.29f},{28.7f,.05f,.05f,-1.26f}},.67f,.086f,24);
        for(float s:{-1.f,1.f}){
            m.bar({-11.2f,s*6.5f,24.4f},{-6.8f,s*6.5f,28.1f},1.18f,.92f,web);
            m.bar({-6.8f,s*6.5f,28.1f},{4.32f,s*6.5f,27.8f},1.25f,.86f,web);
            m.bar({4.32f,s*6.5f,27.8f},{10.2f,s*6.5f,23.4f},1.25f,.78f,edge);
        }
        skin({-1,0,0},{},carbon,{{14.08f,13.7f,12.3f},{14.43f,14.45f,12.76f},
               {15.53f,14.54f,12.85f},{15.76f,14.3f,12.65f}},.89f,0,28);
        for(float s:{-1.f,1.f}){
            pad({-2,s*12.19f,18.03f},14,1.7f,3.57f,carbon,Axes::rotation(-.055f*s,.053f));
            for(int i=0;i<8;i++)m.rod({-7.f+i*1.45f,s*13.23f,17.28f},{-7.f+i*1.45f,s*13.23f,19.12f},.8f,metal);
            m.rod({-14.45f,s*3.24f,18.7f},{-11,s*4.f,24},1.14f,bag);
            m.rod({-11,s*4.f,24},{-5.5f,s*4.84f,28.2f},1.2f,bag);
            m.rod({-5.5f,s*4.84f,28.2f},{3,s*4.72f,28.14f},1.21f,bag);
            m.rod({3,s*4.72f,28.14f},{9.92f,s*4.78f,23.5f},1.22f,bag);
        }
        pad({-14.6f,0,18.7f},3.18f,10.9f,6.8f,rubber);
        pad({-16.3f,0,18.9f},.61f,4.38f,1.36f,0xf0a448);
        pad({12.77f,0,19.81f},3.93f,7.17f,7.1f,metal,Axes::rotation(0,.21f));
        pad({14.1f,0,19.87f},2.31f,4.23f,4.6f,carbon);
        for(float s:{-1.f,1.f}){
            m.rod({-6.2f,s*7.33f,10.2f},{-3.4f,s*8.72f,2.17f},.98f,band);
            m.rod({-3.4f,s*8.72f,2.17f},{7.2f,s*6.5f,1.82f},.79f,edge);
        }
        // A split lower face guard and ear-cup yokes move with the neck.
        const auto detail=outfit(c.cfg.skinId).accent;
        for(float s:{-1.f,1.f}){
            Axes slope=Axes::rotation(-.91f*s,.24f);
            pad({8.47f,s*7.04f,5.73f},8.3f,2.7f,5.1f,web,slope);
            m.bar({10.87f,s*5.23f,5.1f},{7,s*8.56f,5.73f},.87f,.74f,detail);
            m.bar({-5.73f,s*13.9f,14.91f},{-4.44f,s*15.57f,10.31f},1.24f,1.18f,metal);
            m.bar({-4.44f,s*15.57f,10.31f},{1.75f,s*15.57f,10.31f},1.06f,1.21f,carbon);
            m.tube({-1.26f,s*15.84f,12.03f},4.8f,.85f,carbon,Scene::normalAxes({0,s,0}));
            m.tube({-1.26f,s*16.36f,12.03f},2.56f,.54f,detail,Scene::normalAxes({0,s,0}));
            m.bar({-15.83f,s*3.28f,21.3f},{-11.93f,s*6.76f,24.46f},1.38f,1.12f,edge);
            m.bar({-11.93f,s*6.76f,24.46f},{-5.82f,s*6.81f,27.88f},1.25f,1.02f,detail);
            m.bar({7.5f,s*9.62f,15.84f},{11.14f,s*6.2f,15.81f},.96f,.89f,detail);
        }
        headwear();
        // Lower jaw tapers toward the chin. The seals follow the curved
        // visor and cheek with a much narrower lip at the bridge.
        skin({9.48f,0,0},{},rubber,{{.04f,.12f,.2f,-2.05f},{.53f,2.72f,3.4f,-1},
            {1.25f,3.68f,4.69f,-.59f},{2.37f,4.1f,5.62f,-.22f},
            {3.1f,4.3f,5.07f},{3.47f,3.94f,4.42f}},.83f,0,18);
        skin({12.7f,0,0},{},carbon,{{3.08f,.64f,2.47f},{4.13f,1.24f,4.04f},
            {7.14f,1.52f,3.41f},{8.66f,1.17f,2.16f},{10.44f,.72f,1.36f}},.74f,0,16);
        for(float s:{-1.f,1.f}){
            for(int j=0;j<4;j++){
                float z=4.1f+j*.93f;
                m.bar({14.14f,.39f*s,z},{13.78f,s*(3.33f-.22f*j),z+.56f},.32f,.33f,metal);
            }
            m.bar({14.41f,s*.68f,9.78f},{13.44f,s*3.55f,10.92f},.61f,.45f,rubber);
            m.bar({-13.8f,s*7.31f,15.34f},{-10.57f,s*10.05f,10.21f},1.63f,.89f,edge);
            m.bar({-10.57f,s*10.05f,10.21f},{-7.56f,s*10.37f,7.26f},1.53f,.9f,band);
            m.tube({-11.23f,s*10.36f,11.05f},1.27f,.57f,metal,Scene::normalAxes({-.38f,s,0}));
            // Raised cloth seam over the curved temple and the crown.
            V last={-11.42f,s*9.68f,21};
            const V path[]={{-6.67f,s*11.66f,22.45f},{-.75f,s*11.9f,22.35f},
                {5.71f,s*10.64f,22.4f},{9.84f,s*8.44f,21.47f}};
            for(V p:path){m.rod(last,p,.45f,edge);last=p;}
        }
        m.root=save;m.frame=old;
    }
    #include "RangeGloves.inl"
    #include "RangeWardrobe.inl"
    #include "RangeSwim.inl"
    void build(){
        if(c.afloat()){swim();return;}
        m.root=origin;m.frame=yaw;
        V shoulders=toLocal(c.chest());
        // Respiratory movement decays during travel and sight alignment.
        float inhale=(.51f*std::sin(1.94f*c.visualTime)+.08f*std::sin(3.88f*c.visualTime))
                   *(1-.85f*cap(travel,0,1))*(1-.87f*c.focus);
        shoulders=shoulders+V{.29f,0,1}*inhale;
        float step=gait;
        float sway=travel*(1-.76f*air);
        float glide=inspection?0:c.slideMix;
        Axes belt=Axes::rotation(.12f*glide,.037f*crouch+.26f*glide,-.019f*std::sin(step)*sway-.14f*glide);
        Axes upper=c.upperBody();
        auto pivot=[&](V joint,Axes rotation){
            m.frame=yaw.local(rotation);m.root=origin+yaw.apply(joint)-m.frame.apply(joint);
        };
        V hip={-6-10*crouch+air*4,1.35f*std::sin(step)*sway,91.f-crouch*45.f-std::cos(step*2)*travel*1.91f-3.35f*air};
        hip=hip*(1-glide)+V{0,2,14}*glide;
        V direction=inspection?V{}:unit({yaw.f.dot(c.velocity),yaw.r.dot(c.velocity),0});
        pivot(hip,belt);
        skin(hip,{},pants,{{-13,3,6},{-10,11,17},{-6,13.62f,19.78f},{2,14,19},
           {7,13.85f,17.81f},{10,11,15}},.79f,.41f);
        m.root=origin;m.frame=yaw;
        cloth(hip,shoulders,10.75f,15.2f,shirt,1.16f,.54f);
        V mid=shoulders+V{-1.3f,0,-14};
        pivot(shoulders,upper);
        armor(mid);
        // Raised roll-top, offset webbing, adjustable tension straps and a
        // sculpted shoulder seam follow the breastplate instead of the pelvis.
        const auto& look=outfit(c.cfg.skinId);
        V pack=mid+V{-23,0,1};
        pad(pack,9,27,28,bag,Axes::rotation(0,.07f));
        pad(pack+V{-4,0,8},6.6f,28,11,shirtFold,Axes::rotation(0,.1f));
        pad(pack+V{-5,0,-6},5.9f,23,12,web);
        for(float side:{-1.f,1.f}){
            V a=pack+V{-8,side*9,13},b=pack+V{-8.35f,side*9,-12};
            m.bar(a,b,2.6f,1.14f,edge);
            m.bar(a+V{-.61f,side*.86f,-.73f},b+V{-.61f,side*.86f,1.79f},.24f,.31f,trim);
            pad(a+V{-.1f,0,-9},1.8f,4,4,carbon);
            pad(a+V{-1.1f,0,-9},.47f,2.87f,1.73f,look.accent);
            V cap=mid+V{-.8f,side*20,13};
            Axes capLine=Axes::rotation(0,-.073f,side*-.26f);
            skin(cap,capLine,shirt,{{-5,6,4},{-3,9.5f,6.19f},{.94f,10.49f,6.44f},
                {4.27f,8.3f,5.78f},{6.29f,5.36f,3.64f,-.57f},{6.77f,.1f,.1f,-1}},.86f,.27f);
            skin(cap+V{0,side*3.18f,2},capLine,web,{{-2.64f,7,3.73f},{-2.12f,8.92f,4.83f},
                {1.24f,8.3f,4.4f},{3.4f,5.87f,3.17f},{3.7f,.27f,.19f}},.72f,.09f);
            m.bar(cap+V{-4,side*6.86f,2.27f},cap+V{3,side*6.86f,2.4f},.48f,.43f,trim);
            m.bar(cap+V{5,side*5,1},cap+V{-5,side*5,1},.47f,1.1f,look.accent);
        }
        pad(pack+V{-8.2f,0,7},1.05f,14.6f,8.2f,carbon);
        m.digit(pack+V{-8.91f,-3,7},6,look.number/10,look.accent,false);
        m.digit(pack+V{-8.91f,3,7},6,look.number,look.accent,false);
        // Side gussets, zipper tracks and laced shock cord on the lower pocket.
        for(float s:{-1.f,1.f}){
            V pocket=pack+V{-.43f,s*14.32f,-4.69f};
            pad(pocket,8.42f,5.59f,16.83f,shirtFold,Axes::rotation(0,-.09f));
            pad(pocket+V{-.55f,0,5.88f},9.73f,6.04f,4.9f,edge);
            m.bar(pocket+V{-4.44f,0,-6.3f},pocket+V{-5.09f,0,6.9f},1.61f,.93f,web);
            m.box(pocket+V{-5.53f,0,3}, {1.21f,2.73f,2.1f},metal);
            m.bar(pack+V{-8.25f,s*6.84f,1},pack+V{-8.36f,s*6.84f,-11},.77f,.82f,metal);
            m.bar(pack+V{-8.27f,s*6.8f,1},pack+V{-8.27f,0,1},.65f,.67f,edge);
            for(int j=0;j<3;j++){
                V loop=pack+V{-8.61f,s*5.91f,-1.62f-3.76f*j};
                m.box(loop,{1.05f,1.31f,1.57f},carbon);
                if(j!=2)m.bar(loop,loop+V{0,-s*11.82f,-3.76f},.54f,.56f,look.accent);
            }
            V cap=mid+V{-.44f,24.7f*s,14.36f};
            m.bar(cap+V{-4.7f,s*.26f,2.82f},cap+V{0,1.44f*s,-1},1.32f,1.24f,edge);
            m.bar(cap+V{4.7f,s*.26f,2.82f},cap+V{0,1.44f*s,-1},1.32f,1.24f,edge);
        }
        V hips=hip-shoulders;
        tailoring(shoulders,shoulders+V{hips.dot(upper.f),hips.dot(upper.r),hips.dot(upper.u)});
        // Contoured rear yoke, channel stitching and two shoulder adjusters.
        for(float side:{-1.f,1.f}){
            V a=mid+V{-10.35f,14.58f*side,16.55f};
            V b=mid+V{-18.02f,13.9f*side,9.2f};
            V d=mid+V{-20.17f,12.78f*side,-11.6f};
            m.bar(a,b,3.06f,1.25f,band);
            m.bar(b,d,2.65f,1.05f,web);
            pad(b,2.86f,5.73f,5.38f,carbon,Axes::rotation(0,.24f));
            pad(b+V{-1.51f,0,.13f},.68f,3.95f,2.6f,metal,Axes::rotation(0,.24f));
            m.bar(b+V{-1.94f,1.9f,0},b+V{-1.94f,-1.9f,0},.58f,.71f,edge);
            for(int k=0;k<6;k++){
                V st=b+(d-b)*(.22f+k*.12f);
                m.bar(st+V{-.72f,0,0},st+V{-.77f,0,-1.13f},.27f,.32f,trim);
            }
        }
        // Stitched yoke, rear drag handle and flexible hydration tube.
        for(float s:{-1.f,1.f}){
            m.bar(mid+V{-14,9*s,14},mid+V{-16,4*s,17},1.4f,1.7f,carbon);
            for(int j=0;j<5;j++){
                float side=s*(5.2f+j*1.57f);
                m.bar(mid+V{-14.6f,side,13.1f},mid+V{-14.45f,side+.68f*s,13.2f},.23f,.18f,trim);
            }
        }
        m.rod(mid+V{-16,-4,17},mid+V{-16,4,17},1.8f,web);
        m.rod(mid+V{-16,-3,17.58f},mid+V{-16,3,17.58f},.55f,trim);
        V last=mid+V{-16.2f,-12,7};
        for(int j=1;j<=16;j++){
            float t=j/16.f;
            V next=mid+V{-16.2f+30*t,-12-4*std::sin(t*Tau*.5f),7+13*std::sin(t*Tau*.52f)};
            m.rod(last,next,1.23f,j%3==1?web:rubber);last=next;
        }
        head(shoulders+V{5.65f,-.5f,6.65f});
        pivot(hip,belt);
        skin(hip,{},edge,{{5,14.5f,18.59f},{5.25f,15.8f,19.54f},
             {11.37f,15.96f,19.52f},{12,15,18.8f}},.78f);
        for(int i=-3;i<=3;i++){
            float a=i*.44f;
            V pouch=hip+V{-16.49f*std::cos(a),19.94f*std::sin(a),6.32f};
            Axes r=Axes::rotation(-a);
            pad(pouch,6.94f,8.7f,10.81f,i%2?bag:web,r);
            pad(pouch+r.apply({-2.6f,0,2.7f}),2.82f,8.93f,4.41f,i%2?web:bag,r);
            m.tube(pouch+r.apply({-4,0,2.5f}),1.12f,.47f,metal,r.local(Axes::rotation(0,Tau/4)));
        }
        m.root=origin;m.frame=yaw;
        auto v=c.pose();
        for(float s:{-1.f,1.f}){
            legs(s,hip+belt.apply({0,s*10.24f,0}),direction);
            V handle=wristPoint(s<0);
            V wrist=toLocal(v.root+v.frame.apply(handle));
            arms(s,shoulders+upper.apply({-2.46f*s+s*sway*1.87f*std::cos(step+.32f),s*20.6f,-1.1f+.56f*s*sway*std::cos(step)}),wrist);
        }
        m.root={};m.frame={};
    }
};
inline void Scene::operatorMesh(const Course& c) {
    size_t a=triangles.size(),b=solids.size();
    OperatorBody body(*this,c);body.build();body.style(a,b);
}
inline void Scene::gloveMesh(const Course& c) {
    size_t a=triangles.size(),b=solids.size();
    OperatorBody body(*this,c);body.hands();body.style(a,b);
}
} // namespace Loft
