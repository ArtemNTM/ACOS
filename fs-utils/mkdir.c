#include <errno.h>
#include <linux/limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdbool.h>
#include <stdlib.h>
#include <getopt.h>

typedef struct option Option;

int making_directory(const char* dir_name, mode_t mode, bool flag_p) {
    int res = mkdir(dir_name, mode);
    if (res == -1) {
        if (flag_p && errno == EEXIST) {
            return 0;
        }
        fprintf(stderr, "Couldn`t create the directory %s: %s\n", dir_name, strerror(errno));
        return -1;
    }
    return 0;
}

int parsing_directories(const char* dir, mode_t mode) {
    char cur_dir[PATH_MAX + 1];
    cur_dir[0] = '/';
    int i = 1;
    for (; dir[i] != '\0'; ++i) {
        cur_dir[i] = dir[i];
        if (dir[i] == '/') {
            cur_dir[i] = '\0';
            if (making_directory(cur_dir, 0777, true) == -1) {
                return -1;
            }
            cur_dir[i] = '/';
        }
    }
    cur_dir[i] = '\0';
    if (making_directory(cur_dir, mode, true) == -1) {
        return -1;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    int opt;
    bool flag_p = false;
    mode_t mode = 0777;

    Option longopts[] = {
        {"mode", required_argument, NULL, 'm'},
        {0, 0, 0, 0}
    };

    while ((opt = getopt_long(argc, argv, "pm:", longopts, NULL)) != -1) {
        switch(opt) {
            case 'p':
                flag_p = true;
                break;
            case 'm':
                mode = (mode_t)strtoul(optarg, NULL, 8);
                break;
            default:
                fprintf(stderr, "Invalid argument\n");
                return 1;
        }
    }

    for (; optind < argc; ++optind) {
        if (flag_p) {
            if (parsing_directories(argv[optind], mode) == -1) {
                return -1;
            }
        } else {
            if (making_directory(argv[optind], mode, false) == -1) {
                return -1;
            }
        }
    }
    return 0;
}
