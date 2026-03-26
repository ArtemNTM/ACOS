#include <linux/limits.h>
#include <sys/ptrace.h>
#include <sys/user.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <limits.h>
#include <wait.h>

typedef struct Counter{
    char filename[PATH_MAX];
    int counter;
    struct Counter* next;
} Counter;

typedef struct Counters{
    struct Counter* head;
} Counters;

void increment(Counters* counters, char* filename, int value) {
    Counter* current = counters->head;
    while (current != NULL) {
        if (strncmp(current->filename, filename, PATH_MAX) == 0) {
            current->counter += value;
            return;
        }
        current = current->next;
    }
    Counter* new_head = malloc(sizeof(Counter));
    new_head->next = counters->head;
    new_head->counter = value;
    snprintf(new_head->filename, PATH_MAX, "%s", filename);
    counters->head = new_head;
}

void print(Counters* counters) {
    Counter* current = counters->head;
    while (current != NULL) {
        printf("%s:%d\n", current->filename, current->counter);
        current = current->next;
    }
}

void get_filename_from_fd(int pid, int fd, char* filename) {
    char buffer[64];

    snprintf(buffer, sizeof(buffer), "/proc/%d/fd/%d", pid, fd);

    int len = readlink(buffer, filename, PATH_MAX - 1);
    if (len == -1) {
        return;
    }
    filename[len] = '\0';
    return;
}

int main(int argc, char *argv[]) {
    Counters* counters = malloc(sizeof(Counter));
    counters->head = NULL;
    
    int pid = fork();
    if (pid == 0) {
        ptrace(PTRACE_TRACEME, 0, NULL, NULL);
        execlp(argv[1], argv[1], argv[2], argv[3], NULL);
    } else {
        int wstat = 0;
        struct user_regs_struct urs;
        int p_entry = 0;
        int flag = 1;
        uint64_t fd = 0;
        int bytes_num = 0;
        char filename[PATH_MAX];
        while(1) {
            waitpid(pid, &wstat, 0);
            if (WIFSTOPPED(wstat)) {
                if (p_entry) {
                    ptrace(PTRACE_GETREGS, pid, NULL, &urs);
                    if (urs.orig_rax != 1) {
                        flag = 0;
                        p_entry = 0;
                        ptrace(PTRACE_SYSCALL, pid, NULL, NULL);
                        continue;
                    }
                    fd = urs.rdi;
                    flag = 1;
                    p_entry = 0;
                } else {
                    if (!flag) {
                        p_entry = 1;
                        ptrace(PTRACE_SYSCALL, pid, NULL, NULL);
                        continue;
                    }
                    ptrace(PTRACE_GETREGS, pid, NULL, &urs);
                    bytes_num = urs.rax;
                    if (bytes_num > 0) {
                        get_filename_from_fd(pid, fd, filename);
                        increment(counters, filename, bytes_num);
                    }
                    p_entry = 1;
                    flag = 0;
                }
            } else {
                break;
            }
            ptrace(PTRACE_SYSCALL, pid, NULL, NULL);
        }
    }
    print(counters);
}
