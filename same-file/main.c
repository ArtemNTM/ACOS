#include <stdbool.h>
#include <stdio.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>

bool is_same_file(const char* lhs_path, const char* rhs_path) {
    struct stat st1;
    struct stat st2;
    if (stat(lhs_path, &st1) == -1 || stat(rhs_path, &st2) == -1) {
        return false;
    }
    if (st1.st_ino == st2.st_ino) {
        return true;
    }
    return false;
}

int main(int argc, const char* argv[]) {
    if (argc != 3 || argv[1] == NULL || argv[2] == NULL) {
        return -1;
    }
    if (is_same_file(argv[1], argv[2])) {
        printf("yes");
        return 0;
    }
    printf("no");
    return 0;
}
