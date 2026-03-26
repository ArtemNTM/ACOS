#include "linked_list.h"
#include <fcntl.h>
#include <sys/types.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>


typedef struct ListNode ListNode;

struct ListNode* recursive_reading(int fd, ssize_t offset) {
    ListNode* node = malloc(sizeof(ListNode));
    int32_t next_pos = 0;
    
    lseek(fd, offset, SEEK_SET);
    ssize_t value = read(fd, &next_pos, 4);
    if (value != 4) { return NULL; }

    value = read(fd, &node->country_code, 2);
    if (value != 2) { return NULL; }

    value = read(fd, &node->part_number, 4);
    if (value != 4) { return NULL; }
    
    if (next_pos == -1) {
        return node;
    }

    node->next = recursive_reading(fd, next_pos);
    if (node->next == NULL) {
        return NULL;
    }
    return node;
}

struct ListNode* read_linked_list(const char *filepath) {
    int fd = open(filepath, O_RDONLY);
    ListNode* start = recursive_reading(fd, 0);
    if (start == NULL) {
        exit(-1);
    }
    close(fd);
    return start;
}
