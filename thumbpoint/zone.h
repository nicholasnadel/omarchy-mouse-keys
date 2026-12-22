// Positions are in mm from the top left, time in seconds (CLOCK_BOOTTIME).
#pragma once
#include <math.h>
#include <stdbool.h>
#include "settings.h"

enum mode { IDLE, WAIT_PAIR, DECIDING, POINT, DIAL, STRIP, PAGE, IGNORE };
struct zone {
    enum mode mode;
    int id, second_id, scroll_direction;
    double x0,y0, x,y, sx,sy, dx,dy, arc, travel;
    double start, moved, pushed;
    double rx, ry;
    bool strip_enabled, center, fingers;
};
struct movement { int x,y,wheel,wheel_x; double scroll,scroll_x; };

// Notify on first output and on transitions, never on a resting touch.
enum cue { QUIET, POINTER_CUE, SCROLL_CUE };
static inline enum cue activation(enum cue *last, struct movement m) {
    enum cue current=m.scroll || m.scroll_x || m.wheel || m.wheel_x ? SCROLL_CUE :
                     m.x || m.y ? POINTER_CUE : QUIET;
    if (current==QUIET || current==*last) return QUIET;
    *last=current;
    return current;
}

// Only page and strip gestures follow the physical touchpad. Account for
// the virtual mouse's own inversion when sending legacy wheel events.
static inline void orient(struct movement *m, enum mode mode, bool natural, bool mouse_natural) {
    if (mode!=PAGE && mode!=STRIP) return;
    if (natural) {
        m->scroll=-m->scroll;
        m->scroll_x=-m->scroll_x;
    }
    if (natural!=mouse_natural) {
        m->wheel=-m->wheel;
        m->wheel_x=-m->wheel_x;
    }
}

// Only the initial contact selects ThumbPoint. Keep the physical rim native.
static bool top_right;
static double center_x(double width) {
    return top_right ? fmax(width/2, width-19) : width/2;
}

static bool candidate(double x, double y, double width) {
    return fabs(x-center_x(width)) <= 14 && y >= 5 && y <= 17;
}

// Relative to the user's saved settings. The keyboard hook can change this
// between samples without changing the gesture's origin or detection thresholds.
static double pace=1.0;

// Like a spring-loaded wheel. Make the first step discrete, then repeat
// while held. A small neutral band keeps a resting finger quiet.
static int strip_wheel(struct zone *z, double dy, double dt) {
    double offset=fabs(dy);
    int direction=dy>0 ? -1 : 1;
    if (offset<.8 || direction!=z->scroll_direction) {
        z->scroll_direction=0;
        z->ry=0;
    }
    if (!z->scroll_direction) {
        if (offset<1.4) return 0;
        z->scroll_direction=direction;
        return direction;
    }
    double rate=pace*tuning.scroll*fmin(13,1.8+1.9*(offset-.8));
    z->ry+=rate*fmin(dt,.024);
    if (z->ry<1) return 0;
    z->ry-=1;
    return direction;
}

static int take(double *acc, double amount) {
    *acc += amount;
    int whole = (int)*acc;
    *acc -= whole;
    return whole;
}

#include "circle.h"

// Only accept approaches that begin near the top. A circle, a second
// finger or a swipe from the main pad must never start edge scrolling.
static struct movement advance(struct zone *z, int count, int id, double x, double y,
                               double width, bool reject, double t, double dt) {
    struct movement out={0};
    if (!count) { *z=(struct zone){.strip_enabled=z->strip_enabled}; return out; }
    if (count!=1 || reject || z->mode==IGNORE ||
        (z->mode!=IDLE && z->id!=id)) {
        z->mode=IGNORE;
        return out;
    }
    if (z->mode==IDLE) {
        enum mode start=candidate(x,y,width)?DECIDING:IGNORE;
        bool center=start==DECIDING && z->strip_enabled && fabs(x-center_x(width))<=9;
        if (center) start=y<=7.5 ? STRIP : DECIDING;
        *z=(struct zone){ .mode=start, .id=id, .strip_enabled=z->strip_enabled, .center=center,
            .x0=x,.y0=y,.x=x,.y=y,.sx=x,.sy=y,.start=t,.moved=t };
        return out;
    }
    if (hypot(x-z->x,y-z->y)>.45) {
        z->x=x; z->y=y; z->moved=t;
    }
    double dx=x-z->x0, dy=y-z->y0, r=hypot(dx,dy);
    if (r>(z->center?24:20) || dt>.3 ||
        (!z->fingers && ((z->mode!=STRIP && t-z->moved>6) || t-z->start>45))) {
        z->mode=IGNORE;
        return out;
    }
    // Decide from the first stroke. Do not steal vertical motion once
    // pointing or circular scrolling has been selected for this contact.
    if (z->mode==DECIDING) {
        if (tuning.circles) out.wheel=turn(z,x,y);
        if (z->mode==DIAL) return out;
        bool vertical=z->center && fabs(dy)>=1.4 && fabs(dx)<=fmax(1.25,fabs(dy)*.65);
        if (vertical) {
            // Wait for a pause so the beginning of a circle stays quiet.
            if (t-z->moved<.095 && t-z->start<.75) return out;
            z->mode=STRIP;
        } else {
            if (r<1.6) { z->pushed=0; return out; }
            if (!z->pushed) z->pushed=t;
            if (t-z->moved<.085 && t-z->pushed<.42) return out;
            z->mode=POINT;
        }
    } else if (z->mode==DIAL) {
        if (tuning.circles) out.wheel=turn(z,x,y);
        return out;
    }
    if (z->mode==STRIP) {
        out.wheel=strip_wheel(z,dy,dt);
        if (z->scroll_direction)
            out.scroll=-z->scroll_direction*pace*tuning.scroll*fmin(320,75+30*fabs(dy))*fmin(dt,.024);
        return out;
    }
    if (r<=1.1) { z->rx=z->ry=0; return out; }
    double a=fmin(1,(r-1.1)/6);
    double distance=pace*tuning.pointer*1000*a*(.065+.935*a*a)*fmin(dt,.016);
    out.x=take(&z->rx, distance*dx/r);
    out.y=take(&z->ry, distance*dy/r);
    return out;
}

struct touch { int id; double x, y; };

// A pair can straddle the small pointing spot. Accept either landing
// order, including a start on the rim where a downward nudge begins.
static bool pair_start(const struct touch p[2], double width) {
    double center=center_x(width);
    return p[0].y<=19 && p[1].y<=19 &&
        fmin(fabs(p[0].x-center),fabs(p[1].x-center))<=24 &&
        fabs(p[0].x-p[1].x)<=50;
}

// Scroll using the displacement of the pair's midpoint. A small tilt during
// a vertical stroke shouldn't pan the page. Farther nudges travel faster.
static double page_speed(double offset, double other) {
    double distance=fabs(offset);
    if (distance<=1.35 || distance<fabs(other)*.45) return 0;
    double a=fmin(1,(distance-1.35)/6);
    return copysign(38 + 450*a*(.55+.45*a),offset);
}

static inline struct movement fingers(struct zone *z, int n, const struct touch p[2],
                               double width, bool reject, double t, double dt) {
    struct movement out={0};
    if (!n) { *z=(struct zone){0}; return out; }
    if (reject || n>2 || z->mode==IGNORE || (z->mode!=IDLE && dt>.3)) {
        z->mode=IGNORE;
        return out;
    }
    bool first=z->mode==IDLE;
    if (first && n==1 && !candidate(p[0].x,p[0].y,width)) {
        // Don't request a Hyprland override while waiting. One finger stays
        // native and a swipe from elsewhere cannot become a gesture.
        *z=(struct zone){.mode=p[0].y<=19 ? WAIT_PAIR : IGNORE,.fingers=true,
                         .id=p[0].id,.x0=p[0].x,.y0=p[0].y,.start=t};
        return out;
    }
    if (z->mode==WAIT_PAIR) {
        int i=p[0].id==z->id ? 0 : 1;
        if (t-z->start>.12 || i>=n || p[i].id!=z->id ||
            hypot(p[i].x-z->x0,p[i].y-z->y0)>2.5) {
            z->mode=IGNORE;
            return out;
        }
        if (n==1) return out;
        first=true;
    }
    if (first && n==2 && !pair_start(p,width)) {
        z->mode=IGNORE;
        return out;
    }

    // Require continuity of at least one tracking ID across a count change.
    // The remaining finger may be in either slot, and only the first touch
    // of the sequence has to be in the activation zone.
    bool was_pair=z->mode==PAGE;
    if (n==1) {
        if (!first && p[0].id!=z->id && !(was_pair && p[0].id==z->second_id)) {
            z->mode=IGNORE;
            return out;
        }
        if (first || was_pair) {
            *z=(struct zone){.mode=DECIDING,.id=p[0].id,.fingers=true,
                .x0=p[0].x,.x=p[0].x,.sx=p[0].x,
                .y0=p[0].y,.y=p[0].y,.sy=p[0].y,.start=t,.moved=t};
            return out;
        }
        return advance(z,1,p[0].id,p[0].x,p[0].y,width,false,t,dt);
    }
    if (!first && (p[0].id!=z->id && p[1].id!=z->id)) {
        z->mode=IGNORE;
        return out;
    }
    double x=(p[0].x+p[1].x)*.5, y=(p[0].y+p[1].y)*.5;
    if (!was_pair) {
        *z=(struct zone){.mode=PAGE,.fingers=true,.id=p[0].id,.second_id=p[1].id,
                         .x0=x,.y0=y,.start=t};
        return out;
    }
    // page_speed already caps the rate. A long stroke can still be held.
    if (p[0].id!=z->second_id && p[1].id!=z->second_id) {
        z->mode=IGNORE;
        return out;
    }
    double dx=x-z->x0,dy=y-z->y0;
    double vx=page_speed(dx,dy),vy=page_speed(dy,dx);
    out.scroll=pace*tuning.scroll*vy*fmin(dt,.024);
    out.scroll_x=pace*tuning.scroll*vx*fmin(dt,.024);
    // Conventional wheel fallback when the compositor has no virtual pointer.
    if (!vx) z->rx=0;
    if (!vy) z->ry=0;
    out.wheel=take(&z->ry,-out.scroll/42);
    out.wheel_x=take(&z->rx,out.scroll_x/42);
    return out;
}
