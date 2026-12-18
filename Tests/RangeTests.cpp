#include "RangeCore.h"
#include <cassert>
#include <cstdio>
using namespace Loft;
int main(){
    Course c;
    c.emitPulse();assert(c.hits==1 && c.centers==1 && c.score==150 && !c.marks[2].visible);
    c.emitPulse();assert(c.shots==1);
    for(int i=0;i<50;i++)c.advance(.02f);
    assert(c.marks[2].visible && std::abs(c.pitch)<.0001f);
    c.right=1;c.forward=1;
    for(int i=0;i<35;i++)c.advance(.03f);
    assert(c.pos.x>210 && c.pos.y>210 && c.pos.x<310);
    for(int i=0;i<70;i++)c.advance(.1f);
    assert(c.pos.x==474 && c.pos.y==753);
    c.jump();c.advance(.2f);assert(c.lift>40);
    for(int i=0;i<5;i++)c.advance(.2f);
    assert(!c.lift);
    c.start(Reflex,30);c.emitPulse();assert(c.lit!=2);
    c.advance(.25f);assert(c.marks[c.lit].visible);
    for(int i=0;i<303;i++)c.advance(.1f);
    assert(c.screen==Results && c.record && c.best()==150 && c.missed>0);
    c.start(Strafe,60);assert(c.best()==0);float y=c.marks[0].p.y;
    c.advance(.2f);assert(c.marks[0].p.y!=y);
    c.start(Mixed,0);c.firing=true;
    for(int i=0;i<100;i++)c.advance(.05f);
    assert(c.shots>c.gun().cells);
    c.switchTo(2);c.advance(.25f);c.firing=true;c.emitPulse();
    int before=c.shots;for(int i=0;i<10;i++)c.advance(.05f);
    assert(c.shots==before);c.reload();assert(c.refill>0);
    c.screen=Pause;c.advance(.2f);assert(c.refill==c.gun().fill);
    Course copy;
    assert(copy.restore(&c.cfg,sizeof(c.cfg)) && copy.cfg.gear==2 && copy.cfg.best[Reflex][0]==150);
    c.cfg.layouts[2].key[1].alpha=NAN;
    assert(!copy.restore(&c.cfg,sizeof(c.cfg)) && !copy.restore(nullptr,0));
    std::puts("Course tests passed");
}
