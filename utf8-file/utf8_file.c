#include "utf8_file.h"
#include <errno.h>
#include <stdint.h>
#include <unistd.h>

int utf8_write(utf8_file_t* f, const uint32_t* str, size_t count) {
    int num_succes_addings = 0;
    int degree[8];
    degree[0] = 1;
    for (int i = 1; i < 8; ++i) {
        degree[i] = degree[i - 1] * 2;
    }
    unsigned char buf[6];
    for (int j = 0; j < count; ++j) {
        uint32_t value = str[j];
        if (value < 128) {
            unsigned char wr_value = (unsigned char)value;
            ssize_t res = write(f->fd, &wr_value, 1);
            if (res != 1) {
                return -1;
            }
            num_succes_addings += 1;
            continue;
        }
        int len = 0;
        while ((value >> 6) > 0) {
            buf[len] = 0 | (value & ((1 << 6) - 1));
            buf[len] = buf[len] | (1 << 7);
            len += 1;
            value = (value >> 6);
        }
        buf[len] = value;
        if (buf[len] <= ((1 << (7 - len - 1)) - 1)) {
            buf[len] |= (degree[len + 1] - 1) << (8 - len - 1);
        } else {
            buf[len] |= (1 << 7);
            ++len;
            buf[len] = (degree[len + 1] - 1) << (8 - len - 1);
        }
        for (int i = len; i >= 0; --i) {
            ssize_t res = write(f->fd, &buf[i], 1);
            if (res == -1) {
                return -1;
            }
        }
        num_succes_addings += 1;
    }
    return num_succes_addings;
}

int utf8_read(utf8_file_t* f, uint32_t* res, size_t count) {
    size_t len = 0;
    for (int j = 0; j < count; ++j) {
        unsigned char first;
        
        ssize_t val = read(f->fd, &first, 1);
        if (val == 0) {
            return len;
        }
        int bytes_num = 0;
        for (int i = 1; i <= 8; ++i) {
            unsigned char check = (((1 << i) - 1) << (8 - i));
            if ((first & check) == check) {
                ++bytes_num;
                continue;
            }
            break;
        }
        if (bytes_num == 1 || bytes_num > 6) {
            return -1;
        }
        uint32_t word_in_unicode = first & ((1 << (8 - bytes_num - 1)) - 1);
        for (int i = 0; i < bytes_num - 1; ++i) {
            val = read(f->fd, &first, 1);
            if (val == 0) {
                errno = EILSEQ;
                return -1;
            }
            word_in_unicode = (word_in_unicode << 6) | (first & ((1 << 6) - 1));
        }
        res[len] = word_in_unicode;
        ++len;
    }
    return len;
}

utf8_file_t* utf8_fromfd(int fd) {
    utf8_file_t* file = malloc(sizeof(utf8_file_t));
    file->fd = fd;
    return file;
}
