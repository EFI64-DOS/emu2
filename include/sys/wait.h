#ifndef EMU2_PORT_SYS_WAIT_H
#define EMU2_PORT_SYS_WAIT_H

#define WNOHANG 1
#define WIFEXITED(s)   (((s) & 0x7f) == 0)
#define WEXITSTATUS(s) (((s) & 0xff00) >> 8)

static inline int waitpid(int pid, int *status, int options) {
    (void)pid; (void)status; (void)options;
    return -1;
}

#endif
