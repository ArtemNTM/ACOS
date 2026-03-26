#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdbool.h>
#include <stdlib.h>

void write_from_buffer(const char* buffer, size_t n) {
    size_t off = 0;
    size_t m = 0;
    while (off != n) {
        m = write(1, buffer + off, n - off);
        if (m == -1) {
            exit(-1);
        }
        off += m;
    }
}

int main(int argc, char* argv[]) {
    int fd = open(argv[1], O_RDONLY);
    char buffer[512] = {};
    ssize_t n;
    while ((n = read(fd, buffer, 511)) != 0) {
        write_from_buffer(buffer, n);
    }
    while (true) {
        n = read(fd, buffer, 511);
        if (n > 0) {
            write_from_buffer(buffer, n);
            while ((n = read(fd, buffer, 511)) != 0) {
                write_from_buffer(buffer, n);
            }
        }
        if (n == -1) {
            perror("Couldn't read the file");
            return -1;
        }
        usleep(1000);
    }
    close(fd);
    return 0;
}
