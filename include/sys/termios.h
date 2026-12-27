#ifndef EMU2_PORT_TERMIOS_H
#define EMU2_PORT_TERMIOS_H

typedef unsigned int tcflag_t;
typedef unsigned char cc_t;

#define TCSANOW   0
#define TCSADRAIN 1
#define TCSAFLUSH 2
#define TCIFLUSH 0

#define ECHO   0x0008
#define ICANON 0x0100
#define ISIG   0x0001
#define IXON   0x0400
#define ICRNL  0x0100
#define OPOST  0x0001
#define VMIN   6
#define VTIME  5
#define NCCS   20

struct termios {
    tcflag_t c_iflag;
    tcflag_t c_oflag;
    tcflag_t c_cflag;
    tcflag_t c_lflag;
    cc_t     c_cc[NCCS];
};

static inline int tcgetattr(int fd, struct termios *t) {
    (void)fd;
    if (t) {
        for (int i = 0; i < NCCS; i++) t->c_cc[i] = 0;
        t->c_iflag = t->c_oflag = t->c_cflag = t->c_lflag = 0;
    }
    return 0;
}

static inline int tcsetattr(int fd, int opt, const struct termios *t) {
    (void)fd; (void)opt; (void)t;
    return 0;
}

static inline void cfmakeraw(struct termios *t) {
    if (t) t->c_iflag = t->c_oflag = t->c_lflag = 0;
}

static inline int tcflush(int fd, int q) { (void)fd; (void)q; return 0; }

#endif
