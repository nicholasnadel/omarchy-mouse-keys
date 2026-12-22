#pragma once
#include <wayland-client.h>
#include "virtual-pointer.h"

// Use a finger axis for page scrolling. This object never sends pointer motion.
struct scroll {
    struct wl_display *display;
    struct zwlr_virtual_pointer_v1 *pointer;
    bool active[2];
};

static void global(void *data,struct wl_registry *registry,uint32_t name,
                   const char *interface,uint32_t version) {
    (void)version;
    struct scroll *s=data;
    if (strcmp(interface,zwlr_virtual_pointer_manager_v1_interface.name)) return;
    struct zwlr_virtual_pointer_manager_v1 *mgr=wl_registry_bind(registry,name,
        &zwlr_virtual_pointer_manager_v1_interface,1);
    s->pointer=zwlr_virtual_pointer_manager_v1_create_virtual_pointer(mgr,NULL);
    zwlr_virtual_pointer_manager_v1_destroy(mgr);
}
static void removed(void *data,struct wl_registry *registry,uint32_t name) {
    (void)data; (void)registry; (void)name;
}
static void open_scroll(struct scroll *s) {
    s->display=wl_display_connect(NULL);
    if (!s->display) return;
    struct wl_registry *registry=wl_display_get_registry(s->display);
    static const struct wl_registry_listener listener={global,removed};
    wl_registry_add_listener(registry,&listener,s);
    int rc=wl_display_roundtrip(s->display);
    wl_registry_destroy(registry);
    if (rc<0 || !s->pointer || wl_display_roundtrip(s->display)<0) {
        wl_display_disconnect(s->display);
        *s=(struct scroll){0};
    }
}
static int scroll_frame(struct scroll *s,double vertical,double horizontal) {
    if (!s->pointer) return 0;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC,&ts);
    uint32_t ms=(uint32_t)(ts.tv_sec*1000+ts.tv_nsec/1000000);
    const double delta[2]={vertical,horizontal};
    bool pending=false;
    for (unsigned axis=0;axis<2;axis++) {
        if (delta[axis]) {
            wl_fixed_t v=wl_fixed_from_double(delta[axis]);
            if (!v) continue;
            zwlr_virtual_pointer_v1_axis(s->pointer,ms,axis,v);
        } else if (s->active[axis]) {
            zwlr_virtual_pointer_v1_axis_stop(s->pointer,ms,axis);
        } else continue;
        // Hyprland initializes each axis on receipt. Set its source afterwards.
        zwlr_virtual_pointer_v1_axis_source(s->pointer,WL_POINTER_AXIS_SOURCE_FINGER);
        s->active[axis]=delta[axis]!=0;
        pending=true;
    }
    if (!pending) return 0;
    zwlr_virtual_pointer_v1_frame(s->pointer);
    return wl_display_flush(s->display)<0 && errno!=EAGAIN ? -1 : 0;
}
static void close_scroll(struct scroll *s) {
    if (!s->display) return;
    scroll_frame(s,0,0);
    if (s->pointer) zwlr_virtual_pointer_v1_destroy(s->pointer);
    wl_display_flush(s->display);
    wl_display_disconnect(s->display);
}
