#include <stdlib.h>
#include <assert.h>
#include "zone.h"

static int circle(double radius,int direction,double period,int steps) {
    struct zone z={0};
    int wheel=0;
    tuning.steps=steps;
    for (int i=0;i<=200*period;++i) {
        double a=direction*i*M_PI/(50*period);
        struct movement m=advance(&z,1,62,62+radius*cos(a),10+radius*sin(a),125,false,1+.01*i,.01);
        wheel+=m.wheel;
    }
    assert(z.mode==DIAL && wheel*direction<0);
    advance(&z,0,0,0,0,125,false,4,.01);
    assert(z.mode==IDLE);
    return abs(wheel);
}
int main(void) {
    for(int dir=-1;dir<=1;dir+=2) {
        pace=.25;
        int slow=circle(3,dir,.6,8);
        pace=3;
        int fast=circle(3,dir,.6,8);
        pace=1;
        int normal=circle(3,dir,.6,8);
        assert(slow<normal && normal>=12 && fast>normal);
        assert(circle(5,dir,.9,4)<circle(5,dir,.9,16));
        assert(circle(7,dir,1.2,8)>=12);
    }
    struct zone z={0};
    advance(&z,1,1,60,10,125,false,1,.01);
    assert(z.mode==DECIDING);
    advance(&z,2,1,61,10,125,false,1.1,.01);
    advance(&z,1,1,61,10,125,false,1.2,.01);
    assert(z.mode==IGNORE);
    advance(&z,0,0,0,0,125,false,1.3,.01);
    advance(&z,1,2,60,35,125,false,2,.01);
    assert(z.mode==IGNORE);
    advance(&z,0,0,0,0,125,false,2.1,.01);
    for(int i=0;i<20;i++)
        assert(!advance(&z,1,2,60+i,10,125,false,3+.01*i,.01).wheel);
    // Here a straight stroke starts sustained pointing once it settles.
    struct movement m=advance(&z,1,2,79,10,125,false,3.31,.01);
    assert(z.mode==POINT && m.x>0 && !m.wheel);
    puts("Both circle directions, rates, cancellation and straight strokes passed.");
}
