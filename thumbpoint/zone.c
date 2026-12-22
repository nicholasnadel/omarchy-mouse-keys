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

static const char *settings_path;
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
    int rc=libevdev_uinput_create_from_device(m,LIBEVDEV_UINPUT_OPEN_MANAGED,&out);
    libevdev_free(m);
    return rc?NULL:out;
}

static int emit(struct libevdev_uinput *out, struct movement m) {
    if (!(m.wheel)) return 0;
    if (m.wheel && libevdev_uinput_write_event(out,EV_REL,REL_WHEEL,m.wheel)) return -1;
    return libevdev_uinput_write_event(out,EV_SYN,SYN_REPORT,0);
}

struct reader {
    struct zone z;
    bool granted;
    double last, pulse;
};

static int sample(struct reader *r,struct libevdev *pad,struct libevdev_uinput *out) {
    int n=0,id=0,x=0,y=0;
    bool block=false;
    for (int i=0;i<libevdev_get_num_slots(pad);++i) {
        int track=libevdev_get_slot_value(pad,i,ABS_MT_TRACKING_ID);
        if (track<0) continue;
        n++; id=track;
        x=libevdev_get_slot_value(pad,i,ABS_MT_POSITION_X);
        y=libevdev_get_slot_value(pad,i,ABS_MT_POSITION_Y);
        if (libevdev_has_event_code(pad,EV_ABS,ABS_MT_TOOL_TYPE))
            block |= libevdev_get_slot_value(pad,i,ABS_MT_TOOL_TYPE)==MT_TOOL_PALM;
    }
    const struct input_absinfo *ax=libevdev_get_abs_info(pad,ABS_MT_POSITION_X);
    const struct input_absinfo *ay=libevdev_get_abs_info(pad,ABS_MT_POSITION_Y);
    double t=now(),dt=t-r->last;
    r->last=t;
    if (r->z.mode==IDLE && n) read_settings(settings_path);
    if (r->z.mode!=IGNORE)
        block |= !access(HELD,F_OK) || (r->granted && access(GRANT,F_OK));
    struct movement m=advance(&r->z,n,id,(x-ax->minimum)/(double)ax->resolution,
        (y-ay->minimum)/(double)ay->resolution,(ax->maximum-ax->minimum)/(double)ax->resolution,
        block,t,dt);
    if (r->z.mode==IDLE || r->z.mode==IGNORE) {
        if (r->granted) {
            command("if thumbpoint_zone then thumbpoint_zone.finish() end");
            r->granted=false;
        }
        return 0;
    }
    if (!r->granted) {
        if (!command("if not thumbpoint_zone then dofile(os.getenv('HOME')..'/.local/lib/thumbpoint/zone/zone.lua') end thumbpoint_zone.begin()") ||
            access(GRANT,F_OK)) {
            r->z.mode=IGNORE;
            return 0;
        }
        r->granted=true;
        r->pulse=0;
    }
    if (t-r->pulse>.10) {
        int fd=open(BEAT,O_CREAT|O_WRONLY|O_NOFOLLOW|O_CLOEXEC,0600);
        if (fd<0) return -1;
        close(fd);
        r->pulse=t;
    }
    return emit(out,m);
}

static int run(struct libevdev *pad,struct libevdev_uinput *out) {
    struct reader r={.z.mode=IGNORE};
    struct pollfd p={.fd=libevdev_get_fd(pad),.events=POLLIN};
    if (sample(&r,pad,out)) return 1;
    for (;;) {
        int ready=poll(&p,1,r.granted?8:-1);
        if (ready<0 || p.revents&(POLLERR|POLLHUP|POLLNVAL)) return 1;
        if (!ready) {
            if (sample(&r,pad,out)) return 1;
            continue;
        }
        struct input_event ev;
        int rc;
        while ((rc=libevdev_next_event(pad,LIBEVDEV_READ_FLAG_NORMAL,&ev))==0)
            if (ev.type==EV_SYN && ev.code==SYN_REPORT && sample(&r,pad,out)) return 1;
        if (rc!=-EAGAIN) return 1;
    }
}

int main(int argc,char **argv) {
    if (argc!=6) return 1;
    settings_path=argv[5];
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
    int rc=run(pad,out);
    libevdev_uinput_destroy(out);
    libevdev_free(pad);
    close(fd);
    return rc;
}
