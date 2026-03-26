#include "linked_list.h"
#include <sys/mman.h>
#include <stddef.h>
#include <sys/types.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

typedef struct ListNode ListNode;

ListNode* recursive_reading(char* data, off_t offset) {
    ListNode* ptr = malloc(sizeof(ListNode));
    uint32_t next_pos;
    memcpy(&next_pos, data + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(&ptr->country_code, data + offset, sizeof(ptr->country_code));
    offset += sizeof(ptr->country_code);
    memcpy(&ptr->part_number, data + offset, sizeof(ptr->part_number));
    if (next_pos == -1) {
        ptr->next = NULL;
        return ptr;
    }
    ptr->next = recursive_reading(data, next_pos);
    if (ptr->next == NULL) {
        return NULL;
    }
    return ptr;
}

struct ListNode* read_linked_list(const char *filepath) {
    int fd = open(filepath, O_RDONLY);
    struct stat st;
    if (fstat(fd, &st) == -1) {
        perror("fstat failed");
        exit(1);
    }

    off_t len = st.st_size;
    char* data = mmap(NULL, len, PROT_READ, MAP_PRIVATE, fd, 0);
    if (data == MAP_FAILED) {
        perror("mmap failed");
        exit(1);
    }

    close(fd);
    return recursive_reading(data, 0);
}
