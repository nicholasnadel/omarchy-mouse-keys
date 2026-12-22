#define _GNU_SOURCE
#include <libevdev/libevdev-uinput.h>
#include <libevdev/libevdev.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "zone.h"
#include "scroll.h"

static const char *settings_path, *right_path, *no_halo_path;
#define GRANT "thumbpoint-zone-grant"
#define BEAT "thumbpoint-zone-beat"
#define HELD "thumbpoint-held"

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_BOOTTIME,&t);
    return t.tv_sec+t.tv_nsec*1e-9;
}

// Only fixed control messages cross into Hyprland, never touch data.
static bool command(const char *code) {
    pid_t p=fork();
    if (!p) {
        execl("/usr/bin/hyprctl","hyprctl","eval",code,(char*)NULL);
        _exit(1);
    }
    int status;
    return p>0 && waitpid(p,&status,0)==p && WIFEXITED(status) && !WEXITSTATUS(status);
}

static struct libevdev_uinput *mouse(void) {
    struct libevdev *m=libevdev_new();
    struct libevdev_uinput *out=NULL;
    if (!m) return NULL;
    libevdev_set_name(m,"ThumbPoint Zone");
    libevdev_set_id_bustype(m,BUS_VIRTUAL);
    libevdev_enable_event_code(m,EV_KEY,BTN_LEFT,NULL);
    libevdev_enable_event_code(m,EV_REL,REL_X,NULL);
    libevdev_enable_event_code(m,EV_REL,REL_Y,NULL);
    libevdev_enable_event_code(m,EV_REL,REL_WHEEL,NULL);
    libevdev_enable_event_code(m,EV_REL,REL_HWHEEL,NULL);
    int rc=libevdev_uinput_create_from_device(m,LIBEVDEV_UINPUT_OPEN_MANAGED,&out);
    libevdev_free(m);
    return rc?NULL:out;
}

static int emit(struct libevdev_uinput *out, struct movement m) {
    if (!(m.x||m.y||m.wheel||m.wheel_x)) return 0;
    if (m.x && libevdev_uinput_write_event(out,EV_REL,REL_X,m.x)) return -1;
    if (m.y && libevdev_uinput_write_event(out,EV_REL,REL_Y,m.y)) return -1;
    if (m.wheel && libevdev_uinput_write_event(out,EV_REL,REL_WHEEL,m.wheel)) return -1;
    if (m.wheel_x && libevdev_uinput_write_event(out,EV_REL,REL_HWHEEL,m.wheel_x)) return -1;
    return libevdev_uinput_write_event(out,EV_SYN,SYN_REPORT,0);
}

// The bar watches a transient signal. No coordinates or history are stored.
static void notify_bar(enum cue cue) {
    if (cue==QUIET || !access(no_halo_path,F_OK)) return;
    int fd=open("thumbpoint-zone-pulse",O_WRONLY|O_CREAT|O_TRUNC|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK,0600);
    if (fd<0) return;
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME,&ts);
    dprintf(fd,"%lld %s\n",(long long)ts.tv_sec*1000+ts.tv_nsec/1000000,
            cue==POINTER_CUE ? "point" : "scroll");
    close(fd);
}

struct reader {
    enum cue last_cue;
    struct zone z;
    struct scroll scroll;
    bool granted, natural, mouse_natural;
    double last, pulse;
};

static int sample(struct reader *r,struct libevdev *pad,struct libevdev_uinput *out) {
    int n=0;
    struct touch p[2]={0};
    bool block=false;
    const struct input_absinfo *ax=libevdev_get_abs_info(pad,ABS_MT_POSITION_X);
    const struct input_absinfo *ay=libevdev_get_abs_info(pad,ABS_MT_POSITION_Y);
    double width=(ax->maximum-ax->minimum)/(double)ax->resolution;
    for (int i=0;i<libevdev_get_num_slots(pad);++i) {
        int track=libevdev_get_slot_value(pad,i,ABS_MT_TRACKING_ID);
        if (track<0) continue;
        if (n==2) { ++n; break; }
        int x=libevdev_get_slot_value(pad,i,ABS_MT_POSITION_X);
        int y=libevdev_get_slot_value(pad,i,ABS_MT_POSITION_Y);
        p[n++]=(struct touch){track,(x-ax->minimum)/(double)ax->resolution,
                                   (y-ay->minimum)/(double)ay->resolution};
        if (libevdev_has_event_code(pad,EV_ABS,ABS_MT_TOOL_TYPE))
            block |= libevdev_get_slot_value(pad,i,ABS_MT_TOOL_TYPE)==MT_TOOL_PALM;
    }
    double t=now(),dt=t-r->last;
    r->last=t;
    if (r->z.mode==IDLE && n) {
        r->last_cue=QUIET;
        read_settings(settings_path);
        top_right=!access(right_path,F_OK);
        r->z.fingers=!access("thumbpoint-zone-fingers",F_OK);
        r->z.strip_enabled=!r->z.fingers && !access("thumbpoint-zone-strip",F_OK);
    }
    if (r->z.mode!=IGNORE)
        block |= !access(HELD,F_OK) || (r->granted && access(GRANT,F_OK));
    if (r->granted)
        pace=!access("thumbpoint-zone-precise",F_OK) ? .25 :
             !access("thumbpoint-zone-hyper",F_OK) ? 3.0 : 1.0;
    else pace=1.0;
    struct movement m=r->z.fingers ? fingers(&r->z,n,p,width,block,t,dt)
        : advance(&r->z,n,p[0].id,p[0].x,p[0].y,width,block,t,dt);
    orient(&m,r->z.mode,r->natural,r->mouse_natural);
    if (r->scroll.pointer) {
        if (scroll_frame(&r->scroll,m.scroll,m.scroll_x)) return -1;
        if (m.scroll || m.scroll_x) m.wheel=m.wheel_x=0;
    }
    if (r->z.mode==IDLE || r->z.mode==WAIT_PAIR || r->z.mode==IGNORE) {
        if (r->granted) {
            command("if thumbpoint_zone then thumbpoint_zone.finish() end");
            r->granted=false;
        }
        return 0;
    }
    if (!r->granted) {
        #define BEGIN_ZONE "if not thumbpoint_zone then dofile(os.getenv('HOME')..'/.local/lib/thumbpoint/zone/zone.lua') end thumbpoint_zone.begin"
        if (!command(r->z.fingers ? BEGIN_ZONE "(true)" : BEGIN_ZONE "(false)") ||
            access(GRANT,F_OK)) {
            r->z.mode=IGNORE;
            return 0;
        }
        FILE *grant=fopen(GRANT,"r");
        if (!grant) return -1;
        r->natural=fgetc(grant)=='1';
        r->mouse_natural=fgetc(grant)=='1';
        fclose(grant);
        r->granted=true;
        r->pulse=0;
    }
    if (t-r->pulse>.10) {
        int fd=open(BEAT,O_CREAT|O_WRONLY|O_NOFOLLOW|O_CLOEXEC,0600);
        if (fd<0) return -1;
        close(fd);
        r->pulse=t;
    }
    int result=emit(out,m);
    if (!result) notify_bar(activation(&r->last_cue,m));
    return result;
}

static int run(struct reader *r,struct libevdev *pad,struct libevdev_uinput *out) {
    struct pollfd p={.fd=libevdev_get_fd(pad),.events=POLLIN};
    if (sample(r,pad,out)) return 1;
    for (;;) {
        int ready=poll(&p,1,r->granted?8:-1);
        if (ready<0 || p.revents&(POLLERR|POLLHUP|POLLNVAL)) return 1;
        if (!ready) {
            if (sample(r,pad,out)) return 1;
            continue;
        }
        struct input_event ev;
        int rc;
        while ((rc=libevdev_next_event(pad,LIBEVDEV_READ_FLAG_NORMAL,&ev))==0)
            if (ev.type==EV_SYN && ev.code==SYN_REPORT && sample(r,pad,out)) return 1;
        if (rc!=-EAGAIN) return 1;
    }
}

int main(int argc,char **argv) {
    if (argc!=8) return 1;
    settings_path=argv[5];
    right_path=argv[6];
    no_halo_path=argv[7];
    if (!getenv("XDG_RUNTIME_DIR") || chdir(getenv("XDG_RUNTIME_DIR"))) return 1;
    int fd=open(argv[1],O_RDONLY|O_NONBLOCK|O_CLOEXEC);
    struct libevdev *pad=NULL;
    if (fd<0 || libevdev_new_from_fd(fd,&pad) ||
        libevdev_get_id_vendor(pad)!=strtol(argv[2],NULL,16) || libevdev_get_id_product(pad)!=strtol(argv[3],NULL,16) ||
        strcmp(libevdev_get_name(pad),argv[4]) ||
        libevdev_get_num_slots(pad)<1 || libevdev_get_abs_resolution(pad,ABS_MT_POSITION_X)<=0 ||
        libevdev_get_abs_resolution(pad,ABS_MT_POSITION_Y)<=0) return 1;
    struct libevdev_uinput *out=mouse();
    if (!out || !command("dofile(os.getenv('HOME')..'/.local/lib/thumbpoint/zone/zone.lua')")) return 1;
    struct reader r={.z.mode=IGNORE};
    open_scroll(&r.scroll);
    int rc=run(&r,pad,out);
    close_scroll(&r.scroll);
    libevdev_uinput_destroy(out);
    libevdev_free(pad);
    close(fd);
    return rc;
}
