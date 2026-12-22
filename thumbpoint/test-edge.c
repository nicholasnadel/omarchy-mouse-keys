#include <assert.h>
#include <stdio.h>
#include "zone.h"
static double t=1, horizontal=65, page;
static struct zone z={.strip_enabled=true};
static int touch(int n,double x,double y,bool reject) {
    t+=.008;
    struct movement m=advance(&z,n,55,x,y,125,reject,t,.008);
    assert(!m.x && !m.y);
    page+=m.scroll;
    return m.wheel;
}
static int hold(double y,int ticks) {
    int clicks=0;
    for(int i=0;i<ticks;++i) clicks+=touch(1,horizontal,y,false);
    return clicks;
}
static void approach(double start,double end,double sideways) {
    page=0;
    int dir=end>start ? 1 : -1;
    for (int i=0;i<=65;i++) {
        double k=i/65.;
        int wheel=touch(1,65-sideways*(1-k),start+k*(end-start),false);
        assert(wheel*dir<=0 && page*dir>=0);
    }
    assert(hold(end,130)*dir<0 && z.mode==STRIP);
    assert(page*dir>100);
    double before=page;
    assert(!hold(start,30) && before==page);
    page=0;
    assert(hold(start-2*dir,120)*dir>0 && page*dir<0);
    assert(!touch(0,0,0,false));
}
int main(void) {
    approach(21,6,2);
    approach(16,4,2);
    approach(12,7,1);
    approach(9.3,6.3,1);
    approach(3.3,6.5,1);
    approach(10,13,1);
    approach(21,28,1);
    approach(5,3,0);
    approach(5,7,0);
    assert(!hold(5,60));
    assert(hold(3,30*30)>20 && z.mode==STRIP);
    assert(!touch(2,65,5,false) && !hold(5,30));
    assert(!touch(0,0,0,false));
    puts("Center approach, hold, neutral, reversal and second finger passed");
    horizontal=35;
    for(int d=-1;d<=1;d+=2) {
        assert(!hold(4,30));
        assert(!hold(4+d*.6,40));
        assert(!touch(1,38,4.25,false));
        int n=hold(4+2*d,125);
        assert(n*d<0);
        assert(!hold(4,125));
        assert(hold(4-3*d,125)*d>0);
        assert(!touch(0,0,0,false));
        printf("Direction %+d — %d steps in one second, stop and reversal passed\n",d,n);
    }
    horizontal=65;
    assert(!hold(4,5));
    assert(!touch(2,65,6,false));
    assert(!hold(7,60));
    assert(!touch(0,0,0,false));
    assert(!hold(4,5));
    assert(!touch(1,65,6,true));
    assert(!hold(7,60));
    assert(!touch(0,0,0,false));
    assert(!touch(1,65,30,false));
    assert(!hold(4,20));
    assert(!hold(7,60));
    assert(!touch(0,0,0,false));
    assert(!touch(1,25,4,false) && z.mode==STRIP);
    assert(!touch(0,0,0,false));
    assert(!touch(1,65,10,false) && z.mode==DECIDING);
    assert(!touch(0,0,0,false));
    assert(!touch(1,10,3,false) && z.mode==IGNORE);
    assert(!touch(0,0,0,false));
    z.strip_enabled=false;
    assert(!touch(1,65,4,false) && z.mode==DECIDING);
    puts("Cancellation, zone boundaries and pass-through checks passed");
}
