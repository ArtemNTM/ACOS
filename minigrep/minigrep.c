#define PCRE2_CODE_UNIT_WIDTH 8
#include <pcre.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <dirent.h>
#include <string.h>
#include <stdlib.h>
#include <linux/limits.h>
#include <unistd.h>

int recursive_mini_grep(const char* filepath, int* cont, int contsize, const pcre* pattern) {
    struct stat st;
    if (lstat(filepath, &st) == -1) {
        perror("Could not get stat info\n");
        return -1;
    }

    if (!S_ISDIR(st.st_mode)) {
        int fd = open(filepath, O_RDONLY);
        if (fd == -1) {
            fprintf(stderr, "Could not open the file: %s\n", filepath);
            return -1;
        }
        if (st.st_size == 0) {
            close(fd);
            return 0;
        }
        char* buf = mmap(0, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
        if (buf == MAP_FAILED) {
            close(fd);
            fprintf(stderr, "Could not mmap the file: %s\n", filepath);
            return -1;
        }
        close(fd);
        int start = 0;
        int rc = pcre_exec(pattern, NULL, buf, (int)st.st_size, start, 0, cont, contsize);
        int left = 0;
        int right = 0;
        int cnt = 0;
        int pos = 0;
        while (rc != PCRE_ERROR_NOMATCH) {
            left = cont[0];
            right = cont[1];
            while (left > 0 && *(buf + left - 1) != '\n') {
                --left;
            }
            while (right < st.st_size && *(buf + right) != '\n') {
                ++right;
            }
            
            while (pos < left) {
                if (buf[pos] == '\n') {
                    ++cnt;
                }
                ++pos;
            }
            char* str = malloc(right - left + 1);
            memcpy(str, buf + left, right - left);
            str[right - left] = '\0';
            printf("%s:%d: %s\n", filepath, cnt + 1, str);
            free(str);
            start = right;
            rc = pcre_exec(pattern, NULL, buf, (int)st.st_size, start, 0, cont, contsize);
        }
        munmap(buf, st.st_size);
        return 0;
    }

    DIR* d = opendir(filepath);
    struct dirent* de;
    char new_path[PATH_MAX + 1];
    while ((de = readdir(d)) != NULL) {
        if ((de->d_name[0] == '.' && !de->d_name[1]) ||
            (de->d_name[0] == '.' && de->d_name[1] == '.' && !de->d_name[2])) {
                continue;
        }
        snprintf(new_path, sizeof(new_path), "%s/%s", filepath, de->d_name);
        if (recursive_mini_grep(new_path, cont, contsize, pattern) == -1) {
            return -1;
        }
    }
    closedir(d);
    return 0;
}

int main(int argc, char* argv[]) {
    const char* regex = argv[1];
    const char* dir = argv[2];

    const char* errstr = NULL;
    int erroff;
    pcre* pattern = pcre_compile(regex, PCRE_MULTILINE, &errstr, &erroff, NULL);
    if (!pattern) {
        fprintf(stderr, "Could not compile the regex at offset %u: %s\n", erroff, errstr);
        return 1;
    }

    int cont[60];
    if (recursive_mini_grep(dir, cont, (int)(sizeof(cont)/sizeof(cont[0])), pattern) == -1) {
        pcre_free(pattern);
        return -1;
    }

    pcre_free(pattern);
    return 0;
}
