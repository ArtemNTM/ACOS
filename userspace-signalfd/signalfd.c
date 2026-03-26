#define _GNU_SOURCE
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <stdio.h>

typedef struct sigaction st_sa;

int glob_fd = 0;

void handler(int sig_num) {
    if (write(glob_fd, &sig_num, sizeof(int)) == -1) {
        return;
    }
    lseek(glob_fd, -4, SEEK_CUR);
}

int signalfd() {
    int fd = open("signals", O_RDWR | O_CREAT | O_TRUNC , 0666);
    glob_fd = fd;
    sigset_t mask;
    sigfillset(&mask);
    st_sa sa;
    sa.sa_flags = SA_RESTART;
    sa.sa_handler = handler;
    for (int sig_num = 1; sig_num < 32; ++sig_num) {
        if (sig_num == SIGKILL || sig_num == SIGSTOP) {
            continue;
        }
        sigdelset(&mask, sig_num);
        sa.sa_mask = mask;
        sigaction(sig_num, &sa, NULL);
        sigaddset(&mask, sig_num);
    }
    return fd;
}
