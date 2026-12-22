#pragma once
// Use change of tangent, not angle around a fixed center. The thumb can
// trace circles anywhere in reach, including slightly drifting ovals.
static int turn(struct zone *z, double x, double y) {
    double dx=x-z->sx, dy=y-z->sy, len=hypot(dx,dy);
    if (len < 1.35) return 0;
    z->sx=x; z->sy=y;
    z->travel += len;
    double delta=0;
    if (z->dx || z->dy)
        delta=atan2(z->dx*dy-z->dy*dx, z->dx*dx+z->dy*dy);
    z->dx=dx; z->dy=dy;
    if (fabs(delta)>1.65) { z->arc=0; return 0; } // reversal or sharp jump
    // Keep recognition independent of speed. Scale only new dial travel.
    z->arc+=z->mode==DIAL ? pace*delta : delta;
    if (z->mode == DECIDING && z->travel >= 5 && fabs(z->arc)>1.28) {
        z->mode=DIAL;
        int first=z->arc>0 ? -1 : 1; // positive screen angle = clockwise = down
        z->arc=0;
        return first;
    }
    if (z->mode != DIAL) return 0;
    double step=2*M_PI/tuning.steps;
    int clicks=(int)(z->arc/step);
    z->arc-=clicks*step;
    return -clicks;
}
