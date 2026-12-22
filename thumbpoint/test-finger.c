#include <assert.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "scroll.h"
int main(void) {
    (void)open_scroll;
    int fd[2];
    assert(!socketpair(AF_UNIX,SOCK_STREAM,0,fd));
    struct scroll s={.display=wl_display_connect_to_fd(fd[0])};
    assert(s.display);
    s.pointer=(void*)wl_proxy_create((void*)s.display,&zwlr_virtual_pointer_v1_interface);
    assert(s.pointer);
    assert(!scroll_frame(&s,-1.5,0));
    assert(!scroll_frame(&s,-1.25,2.5));
    assert(!scroll_frame(&s,0,1.5));
    assert(!scroll_frame(&s,0,0));
    assert(!scroll_frame(&s,0,0));
    uint32_t buf[128];
    ssize_t n=recv(fd[1],buf,sizeof buf,MSG_DONTWAIT);
    assert(n>0);
    unsigned expected[]={3,5,4, 3,5,3,5,4, 6,5,3,5,4, 6,5,4};
    int i=0;
    for(int k=0;k<n/4;k+=(buf[k+1]>>16)/4) {
        unsigned op=buf[k+1]&65535;
        assert(i<16 && op==expected[i++]);
        if(op==3) {
            if (i<=4) assert(buf[k+3]==WL_POINTER_AXIS_VERTICAL_SCROLL && (int32_t)buf[k+4]<0);
            else assert(buf[k+3]==WL_POINTER_AXIS_HORIZONTAL_SCROLL && (int32_t)buf[k+4]>0);
        }
        if(op==5) assert(buf[k+2]==WL_POINTER_AXIS_SOURCE_FINGER);
        if(op==6) assert(buf[k+3]==(i==9?WL_POINTER_AXIS_VERTICAL_SCROLL:WL_POINTER_AXIS_HORIZONTAL_SCROLL));
    }
    assert(i==16);
    close_scroll(&s); close(fd[1]);
    puts("Wayland protocol replay passed: finger scrolling on both axes, independent axis stops, no motion.");
}
