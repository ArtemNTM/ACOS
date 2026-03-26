#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <getopt.h>
#include <fcntl.h>
#include <linux/limits.h>
#include <dirent.h>
#include <errno.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stdbool.h>
#include <string.h>

int remove_objects(const char* path, bool flag_r) {
    struct stat st;
    if (lstat(path, &st) == -1) {
        perror("Couldn't get stat info about object");
        return -1;
    }
    
    if (!S_ISDIR(st.st_mode)) {
        if (unlink(path) == -1) {
            perror("Couldn't delete file/link");
            return -1;
        }
        return 0;
    }
    if (!flag_r) {
        errno = EISDIR;
        fprintf(stderr, "rm: can't remove %s: %s\n", path, strerror(errno));
        return -1;
    }

    DIR* d = opendir(path);

    struct dirent* de;
    char correct_path[PATH_MAX + 1];
    while ((de = readdir(d)) != NULL) {
        if ((de->d_name[0] == '.' && !de->d_name[1]) ||
            (de->d_name[0] == '.' && de->d_name[1] == '.' && !de->d_name[2])) {
                continue;
        }
        snprintf(correct_path, sizeof(correct_path), "%s/%s", path, de->d_name);
        if (remove_objects(correct_path, flag_r) == -1) {
            return -1;
        }
    }
    closedir(d);
    if (unlinkat(AT_FDCWD, path, AT_REMOVEDIR) == -1) {
        perror("Couldn't delete the directory");
        return -1;
    };
    return 0;
}

int main(int argc, char* argv[]) {
    int opt;
    bool flag_r = false;

    while ((opt = getopt(argc, argv, "r")) != -1) {
        if (opt == 'r') {
            flag_r = true;
        }
    }

    for (; optind < argc; ++optind) {
        if (remove_objects(argv[optind], flag_r) == -1) {
            return -1;
        }
    }
    return 0;
}
