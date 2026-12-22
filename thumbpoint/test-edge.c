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
    approach(17,6,2);
    approach(16,4,2);
    approach(12,7,1);
    approach(9.3,6.3,1);
    approach(5.3,8.5,1);
    approach(10,13,1);
    approach(16,23,1);
    approach(5,3,0);
    approach(5,7,0);
    assert(!hold(5,60));
    assert(hold(3,30*30)>20 && z.mode==STRIP);
    assert(!touch(2,65,5,false) && !hold(5,30));
    assert(!touch(0,0,0,false));
    puts("Center approach, hold, neutral, reversal and second finger passed");
    horizontal=61;
    for(int d=-1;d<=1;d+=2) {
        assert(!hold(6,30));
        assert(!hold(6+d*.6,40));
        assert(!touch(1,64,6.25,false));
        int n=hold(6+2*d,125);
        assert(n*d<0);
        assert(!hold(6,125));
        assert(hold(6-3*d,125)*d>0);
        assert(!touch(0,0,0,false));
        printf("Direction %+d — %d steps in one second, stop and reversal passed\n",d,n);
    }
    horizontal=65;
    assert(!hold(6,5));
    assert(!touch(2,65,6,false));
    assert(!hold(7,60));
    assert(!touch(0,0,0,false));
    assert(!hold(6,5));
    assert(!touch(1,65,6,true));
    assert(!hold(7,60));
    assert(!touch(0,0,0,false));
    assert(!touch(1,65,30,false));
    assert(!hold(6,20));
    assert(!hold(7,60));
    assert(!touch(0,0,0,false));
    assert(!touch(1,25,6,false) && z.mode==IGNORE);
    assert(!touch(0,0,0,false));
    assert(!touch(1,65,10,false) && z.mode==DECIDING);
    assert(!touch(0,0,0,false));
    assert(!touch(1,10,3,false) && z.mode==IGNORE);
    assert(!touch(0,0,0,false));
    z.strip_enabled=false;
    assert(!touch(1,65,4,false) && z.mode==IGNORE);
    for (int strip=0;strip<2;strip++) {
        z.strip_enabled=strip;
        const double native[][2]={{62,0},{62,4.99},{47,10},{78,10},{63,17.1}};
        for (unsigned i=0;i<sizeof(native)/sizeof(native[0]);i++) {
            touch(0,0,0,false);
            assert(!touch(1,native[i][0],native[i][1],false) && z.mode==IGNORE);
            assert(!hold(10,100) && z.mode==IGNORE);
        }
    }
    touch(0,0,0,false);
    touch(1,65,6,false);
    pace=.25;
    int slow=hold(9,125);
    pace=1;
    int normal=hold(9,125);
    pace=3;
    int fast=hold(9,125);
    assert(fast<normal && normal<slow && slow<0);
    puts("Cancellation, zone boundaries and pass-through checks passed");
}
