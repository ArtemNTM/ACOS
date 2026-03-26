#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>

enum {
    MAX_ARGS_COUNT = 256,
    MAX_CHAIN_LINKS_COUNT = 256
};

typedef struct {
    char* command;
    uint64_t argc;
    char* argv[MAX_ARGS_COUNT];
} chain_link_t;

typedef struct {
    uint64_t chain_links_count;
    chain_link_t chain_links[MAX_CHAIN_LINKS_COUNT];
} chain_t;

void create_chain(char* command, chain_t* chain) {
    int num = 1;
    for (int i = 0; command[i] != '\0'; ++i) {
        if (command[i] == '|') {
            ++num;
        }
    }

    chain->chain_links_count = num;

    int cur = 0;
    for (int i = 0; i < num; ++i) {
        int prev_j = 0;
        chain->chain_links[i].argc = 0;
        for (int j = 0; ; ++j) {
            if ((command[cur + j] == ' ' || command[cur + j] == '\0') && prev_j == 0) {
                chain->chain_links[i].command = (char*)malloc(j + 1);
                memcpy(chain->chain_links[i].command, command + cur, j);
                chain->chain_links[i].command[j] = '\0';
            }

            if (command[cur + j] == ' ' || command[cur + j] == '\0') {
                uint64_t argc = chain->chain_links[i].argc;
                chain->chain_links[i].argv[argc] = (char*)malloc(j - prev_j + 1);
                memcpy(chain->chain_links[i].argv[argc], command + cur + prev_j, j - prev_j);
                chain->chain_links[i].argv[argc][j - prev_j] = '\0';
                ++chain->chain_links[i].argc;
                if (command[cur + j] == '\0') {
                    prev_j = j;
                    break;
                }
                prev_j = j + 1;
                while (command[cur + prev_j] == ' ') {
                    j = prev_j;
                    ++prev_j;
                }
                continue;
            }
            if (command[cur + j] == '|') {
                cur += j + 2;
                break;
            }
        }
        uint64_t argc = chain->chain_links[i].argc;
        chain->chain_links[i].argv[argc] = NULL;
        if (command[cur + prev_j] == '\0') {
            break;
        }
    }
}

void close_pipes(int fd[MAX_CHAIN_LINKS_COUNT - 1][2], int num) {
    for (int j = 0; j < num; ++j) {
        close(fd[j][0]);
        close(fd[j][1]);
    }
}

void run_chain(chain_t* chain) {
    int num = chain->chain_links_count;

    int fd[MAX_CHAIN_LINKS_COUNT - 1][2];
    for (int i = 0; i < num - 1; ++i) {
        if (pipe(fd[i]) == -1) {
            perror("pipe");
            exit(1);
        }
    }

    int children[MAX_CHAIN_LINKS_COUNT];
    for (int i = 0; i < num; ++i) {
        int pid = fork();
        if (pid == -1) {
            perror("fork");
            exit(1);
        }

        if (pid == 0) {
            if (i > 0) {
                dup2(fd[i - 1][0], STDIN_FILENO);
            }
            if (i < num - 1) {
                dup2(fd[i][1], STDOUT_FILENO);
            }

            close_pipes(fd, num - 1);

            chain_link_t* link = &chain->chain_links[i];
            execvp(link->command, link->argv);
            perror("execvp");
            exit(1);
        } else {
            children[i] = pid;
        }
    }

    close_pipes(fd, num - 1);
    for (int i = 0; i < num; ++i) {
        int status = 0;
        waitpid(children[i], &status, 0);
    }
}

int main(int argc, char* argv[]) {
    chain_t chain;
    create_chain(argv[1], &chain);
    run_chain(&chain);
    return 0;
}
