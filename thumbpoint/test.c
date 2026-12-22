#include <assert.h>
#include <stdio.h>
#include "zone.h"
static struct movement trace(struct zone *z, int n, double x, double y, double t) {
    return advance(z,n,42,x,y,125,false,t,.01);
}
static void circle(double radius,int direction,double period,bool strip) {
    struct zone z={0};
    z.strip_enabled=strip;
    int wheel=0;
    for (int i=0;i<=200*period;++i) {
        double a=direction*i*M_PI/(50*period);
        struct movement m=trace(&z,1,62+radius*cos(a),10+radius*sin(a),1+.01*i);
        assert(!m.x && !m.y && !m.scroll);
        wheel+=m.wheel;
    }
    printf("radius %.1f mm, period %.2f s, direction %+d, two turns = %+d steps\n",radius,period,direction,wheel);
    assert(z.mode==DIAL && wheel*direction<=-12 && wheel*direction>=-16);
    assert(!trace(&z,1,z.x,z.y,4).wheel);
    trace(&z,0,0,0,4.01);
    assert(z.mode==IDLE);
}
int main(void) {
    struct zone z={0};
    trace(&z,1,62,9,1);
    assert(z.mode==DECIDING);
    assert(!trace(&z,1,66,9,1.01).x);
    assert(trace(&z,1,66,9,1.10).x>0);
    assert(z.mode==POINT && !trace(&z,1,62,9,1.11).x);
    assert(trace(&z,1,58,9,1.12).x<0);
    assert(!trace(&z,2,58,9,1.13).x && z.mode==IGNORE);
    trace(&z,1,62,9,1.14);
    assert(z.mode==IGNORE);
    trace(&z,0,0,0,1.15);
    trace(&z,1,62,35,1.16);
    trace(&z,1,62,9,1.17);
    assert(z.mode==IGNORE);
    trace(&z,0,0,0,1.18);
    trace(&z,1,62,8,1.19);
    advance(&z,1,42,66,8,125,true,1.2,.01);
    assert(z.mode==IGNORE);
    trace(&z,0,0,0,1.21);
    trace(&z,1,62,8,1.22);
    advance(&z,1,43,66,8,125,false,1.23,.01);
    assert(z.mode==IGNORE);
    trace(&z,0,0,0,1.24);
    trace(&z,1,62,8,1.25);
    trace(&z,1,66,8,1.26);
    assert(!trace(&z,1,66,8,7.27).x && z.mode==IGNORE);
    trace(&z,0,0,0,7.28);
    trace(&z,1,62,8,7.29);
    assert(!trace(&z,1,62,32,7.3).y && z.mode==IGNORE);
    for(int dir=-1;dir<=1;dir+=2) {
        circle(3,dir,.6,false);
        circle(3,dir,.6,true);
        circle(5,dir,.9,false);
        circle(5,dir,.9,true);
        circle(7,dir,1.2,false);
        circle(7,dir,1.2,true);
    }
    puts("Zone tests passed");
}
