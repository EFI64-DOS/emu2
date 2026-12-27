#ifndef EMU2_PORT_SYS_IOCTL_H
#define EMU2_PORT_SYS_IOCTL_H

#define TIOCGWINSZ 0x5413

struct winsize {
    unsigned short ws_row;
    unsigned short ws_col;
    unsigned short ws_xpixel;
    unsigned short ws_ypixel;
};

static inline int ioctl(int fd, unsigned long req, void *arg) {
    (void)fd;
    if (req == TIOCGWINSZ && arg) {
        struct winsize *ws = (struct winsize *)arg;
        ws->ws_row = 25;
        ws->ws_col = 80;
        ws->ws_xpixel = 640;
        ws->ws_ypixel = 400;
        return 0;
    }
    return -1;
}

#endif
