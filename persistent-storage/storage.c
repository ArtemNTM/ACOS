#define _POSIX_C_SOURCE 200809L
#include "storage.h"
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <linux/limits.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <string.h>

int making_directory(const char* dir_name, mode_t mode, bool flag_p) {
    int res = mkdir(dir_name, mode);
    if (res == -1) {
        if (flag_p && errno == EEXIST) {
            return 0;
        }
        fprintf(stderr, "Couldn't create the directory %s: %s\n", dir_name, strerror(errno));
        return -1;
    }
    return 0;
}

int parsing_directories(const char* dir, mode_t mode) {
    char cur_dir[PATH_MAX + 1];
    int i = 0;
    while (dir[i] != '/') {
        cur_dir[i] = dir[i];
        ++i;
    }
    cur_dir[i] = dir[i];
    ++i;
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
    return 0;
}

char* get_key_path(const char* root_path, storage_key_t key) {
    char* buffer = malloc(PATH_MAX + 1);
    size_t i = 0;
    size_t j = 0;
    for (j = 0; root_path[j] != '\0'; ++j) {
        buffer[j] = root_path[j];
    }
    buffer[j] = '/';
    while (key[i] != '\0') {
        if (i != 0 && i % SUBDIR_NAME_SIZE == 0) {
            buffer[++j] = '/';
        }
        buffer[++j] = key[i];
        ++i;
    }
    if (i % SUBDIR_NAME_SIZE == 0) {
        buffer[++j] = '/';
        buffer[++j] = '#';
    }
    buffer[++j] = '\0';
    return buffer;
}

void storage_init(storage_t* storage, const char* root_path) {
    storage->root_path = (char*)root_path;
}

void storage_destroy(storage_t* storage) {
    return;
}

version_t storage_set(storage_t* storage, storage_key_t key, storage_value_t value) {
    char* filepath = get_key_path(storage->root_path, key);
    struct stat st;
    bool start = false;
    if (stat(filepath, &st) != 0) {
        start = true;
    }
    parsing_directories(filepath, 0777);
    int fd = open(filepath, O_RDWR | O_CREAT, 0777);
    version_t version = 0;
    if (!start) {
        if (read(fd, &version, 8) == -1) {
            perror("Cannot read data");
            return -1;
        }
    }
    ++version;
    lseek(fd, -8, SEEK_CUR);
    if (write(fd, &version, 8) == -1) {
        perror("Cannot write version");
        return -1;
    }

    if (!start) {
        lseek(fd, -8, SEEK_END);
    }
    
    uint64_t value_size = strlen(value);
    if (write(fd, &value_size, 8) == -1) {
        perror("Cannot write value size");
        return -1;
    }
    size_t b_num = 0;
    size_t cur = 0;
    while (value_size - b_num != 0) {
        if ((cur = write(fd, value + b_num, value_size - b_num)) == -1) {
            perror("Cannot write data");
            return -1;
        }
        b_num += cur;
    }
    value_size += 16;
    if (write(fd, &value_size, 8) == -1) {
        perror("Cannot write value size");
        return -1;
    }
    close(fd);
    free(filepath);
    return version;
}

version_t storage_get(storage_t* storage, storage_key_t key, returned_value_t returned_value) {
    char* filepath = get_key_path(storage->root_path, key);
    struct stat st;
    if (stat(filepath, &st) != 0) {
        return 0;
    }
    int fd = open(filepath, O_RDONLY);

    version_t version = 0;
    if (read(fd, &version, 8) == -1) {
        perror("Cannot read data");
        return -1;
    }
    uint64_t offset = 0;
    lseek(fd, -8, SEEK_END);
    if (read(fd, &offset, 8) == -1) {
        perror("Cannot read data");
        return -1;
    }
    lseek(fd, -offset, SEEK_END);
    uint64_t length = 0;
    if (read(fd, &length, 8) == -1) {
        perror("Cannot read data");
        return -1;
    }
    size_t b_num = 0;
    size_t cur = 0;
    while (length - b_num != 0) {
        if ((cur = read(fd, returned_value + b_num, length - b_num)) == -1) {
            perror("Cannot read data");
            return -1;
        }
        b_num += cur;
    }
    returned_value[b_num] = '\0';
    close(fd);
    free(filepath);
    return version;
}

version_t storage_get_by_version(storage_t* storage, storage_key_t key, version_t version, returned_value_t returned_value) {
    char* filepath = get_key_path(storage->root_path, key);
    struct stat st;
    if (stat(filepath, &st) != 0) {
        return 0;
    }
    int fd = open(filepath, O_RDONLY);

    version_t version_num = 0;
    if (read(fd, &version_num, 8) == -1) {
        perror("Cannot read data");
        return -1;
    }
    if (version_num < version) {
        return -1;
    }
    uint64_t length = 0;
    int cnt = 1;
    while (cnt != version) {
        if (read(fd, &length, 8) == -1) {
            perror("Cannot read data");
            return -1;
        }
        lseek(fd, length, SEEK_CUR);
        ++cnt;
    }
    if (read(fd, &length, 8) == -1) {
        perror("Cannot read data");
        return -1;
    }

    size_t b_num = 0;
    size_t cur = 0;
    while (length - b_num != 0) {
        if ((cur = read(fd, returned_value + b_num, length - b_num)) == -1) {
            perror("Cannot read data");
            return -1;
        }
        b_num += cur;
    }
    returned_value[b_num] = '\0';
    close(fd);
    free(filepath);
    return version;
}
