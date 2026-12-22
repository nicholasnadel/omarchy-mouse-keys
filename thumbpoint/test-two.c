#include <stdio.h>
#include <assert.h>
#include "zone.h"

static double clock_s;
static struct zone z;
static struct touch a={1,62,10},b={2,82,18};
static struct movement feed(int n,struct touch first,struct touch second,bool reject) {
    clock_s+=.008;
    struct touch p[]={first,second};
    return fingers(&z,n,p,125,reject,clock_s,.008);
}
static struct movement move(int n,double dx,double dy) {
    struct touch p={a.id,a.x+dx,a.y+dy},q={b.id,b.x+dx,b.y+dy};
    return feed(n,p,q,false);
}
static void quiet(struct movement m) {
    assert(!m.x && !m.y && !m.wheel && !m.wheel_x && !m.scroll && !m.scroll_x);
}
static void reset(void) {
    quiet(move(0,0,0));
    assert(z.mode==IDLE);
}
int main(void) {
    for (int natural=0;natural<=1;natural++) for (int mouse=0;mouse<=1;mouse++) {
        for (int mode=POINT;mode<=PAGE;mode++) {
            struct movement m={.x=1,.y=-4,.scroll=3,.scroll_x=-5,.wheel=-6,.wheel_x=7};
            orient(&m,mode,natural,mouse);
            bool page=mode==PAGE || mode==STRIP;
            int sign=page && natural ? -1 : 1;
            int fallback=page && natural!=mouse ? -1 : 1;
            assert(m.x==1 && m.y==-4 && m.scroll==3*sign && m.scroll_x==-5*sign);
            assert(m.wheel==-6*fallback && m.wheel_x==7*fallback);
        }
    }
    enum cue last=QUIET;
    assert(activation(&last,(struct movement){0})==QUIET);
    assert(activation(&last,(struct movement){.x=1})==POINTER_CUE);
    assert(activation(&last,(struct movement){.y=1})==QUIET);
    assert(activation(&last,(struct movement){.scroll=-1})==SCROLL_CUE);
    assert(activation(&last,(struct movement){0})==QUIET);
    assert(activation(&last,(struct movement){.scroll_x=1})==QUIET);
    assert(activation(&last,(struct movement){.x=1})==POINTER_CUE);
    assert(activation(&last,(struct movement){.wheel=1})==SCROLL_CUE);
    // Normal taps, lifting one or both fingers, with no synthetic buttons.
    quiet(move(1,0,0)); quiet(move(1,.1,.3)); reset();
    quiet(move(2,0,0)); quiet(move(2,.3,.35)); quiet(feed(1,b,a,false)); reset();
    for (int sign=-1;sign<=1;sign+=2) {
        quiet(move(1,0,0));
        int y=0;
        for (int i=0;i<950;++i) {
            struct movement m=move(1,0,sign*5);
            assert(!m.wheel && !m.scroll && !m.scroll_x && !m.x);
            y+=m.y;
        }
        assert(y*sign>1000 && z.mode==POINT);
        struct touch fixed={1,62,10+sign*5};
        quiet(feed(2,b,fixed,false));
        assert(z.mode==PAGE);
        for (int i=0;i<10;i++) quiet(feed(2,fixed,b,false));
        struct touch added={2,82,18+sign*6};
        struct movement m=feed(2,fixed,added,false);
        assert(m.scroll*sign>0 && !m.scroll_x && !m.x && !m.y);
        double slow=m.scroll;
        added.y+=sign*5;
        for(int i=0;i<950;++i) {
            m=feed(2,added,fixed,false);
            assert(fabs(m.scroll)>fabs(slow) && m.scroll*sign>0 && !m.x && !m.y);
        }
        quiet(feed(2,b,fixed,false));
        added.y=18-sign*5;
        assert(feed(2,added,fixed,false).scroll*sign<0);
        struct touch left=sign==1?fixed:added;
        quiet(feed(1,left,b,false)); assert(z.mode==DECIDING);
        for(int i=0;i<15;i++) quiet(feed(1,left,b,false));
        left.x+=5;
        for(int i=0;i<30;i++) m=feed(1,left,b,false);
        assert(m.x>0 && !m.y && !m.scroll && !m.scroll_x);
        reset();
        quiet(move(2,0,0));
        m=move(2,5*sign,.5);
        assert(m.scroll_x*sign>0 && !m.scroll && !m.x && !m.y);
        m=move(2,4*sign,-5*sign);
        assert(m.scroll_x*sign>0 && m.scroll*sign<0);
        quiet(move(2,0,0)); reset();
        quiet(move(1,0,0));
        int wheel=0;
        for (int i=0;i<=200;i++) {
            double angle=sign*2*M_PI*i/100;
            m=move(1,5*(cos(angle)-1),5*sin(angle));
            assert(!m.x && !m.y && !m.scroll && !m.scroll_x);
            wheel+=m.wheel;
        }
        assert(z.mode==DIAL && wheel*sign<=-12);
        quiet(move(2,0,0)); assert(z.mode==PAGE); reset();
    }
    struct touch outside={3,64,35},other={4,84,35};
    quiet(feed(1,outside,b,false)); quiet(move(2,0,0)); assert(z.mode==IGNORE); reset();
    quiet(feed(2,outside,other,false)); assert(z.mode==IGNORE); reset();
    quiet(move(1,0,0)); quiet(feed(2,outside,other,false)); assert(z.mode==IGNORE); reset();
    quiet(move(2,0,0)); quiet(feed(2,a,other,false)); assert(z.mode==IGNORE); reset();
    quiet(move(2,0,0)); quiet(feed(2,a,b,true)); assert(z.mode==IGNORE); reset();
    quiet(move(2,0,0)); quiet(move(3,0,0)); quiet(move(1,0,0)); assert(z.mode==IGNORE); reset();
    struct touch rim={1,62,4},side={2,80,10};
    quiet(feed(1,rim,b,false)); quiet(move(1,0,0)); assert(z.mode==IGNORE); reset();
    quiet(feed(2,rim,a,false)); assert(z.mode==PAGE); reset();
    // One finger on the rim never reserves the pad. Pair recognition is
    // independent of slot order and tolerates a short landing delay.
    for (int order=0;order<2;order++) {
        struct touch l={7,78,1.5},r={9,94,.7};
        quiet(feed(1,order?l:r,b,false));
        assert(z.mode==WAIT_PAIR);
        quiet(feed(2,r,l,false)); assert(z.mode==PAGE);
        l.y+=5; r.y+=5;
        assert(feed(2,l,r,false).scroll>0);
        l.y+=48; r.y+=48;
        for (int i=0;i<250;++i) {
            struct movement m=feed(2,l,r,false);
            assert(m.scroll>0 && !m.x && !m.y && z.mode==PAGE);
        }
        reset();
    }
    quiet(feed(1,rim,b,false));
    clock_s+=.2;
    quiet(feed(2,rim,b,false)); assert(z.mode==IGNORE); reset();
    quiet(feed(1,side,b,false)); quiet(move(2,0,4)); assert(z.mode==IGNORE); reset();
    top_right=true;
    quiet(move(1,0,0)); assert(z.mode==WAIT_PAIR); reset();
    struct touch right={1,106,10};
    quiet(feed(1,right,b,false)); assert(z.mode==DECIDING); reset();
    right.x=121;
    quiet(feed(1,right,b,false)); assert(z.mode==WAIT_PAIR); reset();
    top_right=false;
    tuning.circles=false;
    quiet(move(1,0,0));
    for (int i=0;i<=200;i++) {
        double a=2*M_PI*i/100;
        assert(!move(1,5*(cos(a)-1),5*sin(a)).wheel);
    }
    assert(z.mode!=DIAL);
    reset();
    quiet(move(2,0,0));
    double normal=move(2,0,4).scroll;
    pace=.25;
    assert(fabs(move(2,0,4).scroll-normal*.25)<.0001);
    pace=3;
    assert(fabs(move(2,0,4).scroll-normal*3)<.0001);
    pace=1;
    tuning.scroll=.5;
    assert(normal>0 && fabs(move(2,0,4).scroll-normal*.5)<.0001);
    reset();
    quiet(move(1,0,0));
    for (int i=0;i<50;i++) move(1,8,0);
    int full=move(1,8,0).x;
    pace=.25;
    assert(move(1,8,0).x==full/4);
    pace=3;
    assert(move(1,8,0).x==full*3);
    pace=1;
    tuning.pointer=.5;
    assert(full>0 && move(1,8,0).x==full/2);
    puts("Finger-count switching, either lift order, pointing, speed, axes, taps, circles and rejection passed.");
}
