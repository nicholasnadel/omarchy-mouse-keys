#pragma once
#include <math.h>
#include "settings.h"

enum mode { IDLE, DECIDING, DIAL, IGNORE };
struct zone {
    enum mode mode;
    int id;
    double sx,sy, dx,dy, arc, travel;
    double start;
};
struct movement { int wheel; };

static bool candidate(double x, double y, double width) {
    return fabs(x-width/2) <= 24 && y >= 0 && y <= 19;
}

#include "circle.h"

// Select a circle only from a fresh single touch. A straight stroke or a
// second finger hands the entire remaining contact back to libinput.
static struct movement advance(struct zone *z, int n, int id, double x, double y,
                               double width, bool reject, double t, double dt) {
    struct movement out={0};
    if (!n) { *z=(struct zone){0}; return out; }
    if (reject || n!=1 || z->mode==IGNORE ||
        (z->mode!=IDLE && (dt>.3 || z->id!=id))) {
        z->mode=IGNORE;
    } else if (z->mode==IDLE) {
        *z=(struct zone){.mode=candidate(x,y,width)?DECIDING:IGNORE,
                         .id=id,.sx=x,.sy=y,.start=t};
    } else {
        out.wheel=turn(z,x,y);
        if (z->mode==DECIDING && (z->travel>14 || t-z->start>.65))
            z->mode=IGNORE;
    }
    return out;
}
