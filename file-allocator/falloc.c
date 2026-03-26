#include "falloc.h"
#include <sys/stat.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>

void falloc_init(file_allocator_t* allocator, const char* filepath, uint64_t allowed_page_count) {
    struct stat st;
    if (stat(filepath, &st) != -1) {
        int fd = open(filepath, O_RDWR);
        if (fd < 0) {
            perror("Can not open file");
        }
        size_t length = st.st_size;
        char* buf = mmap(NULL, length, PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0);
        if (buf == MAP_FAILED) {
            perror("Mmap mistake");
            close(fd);
            return; 
        }
        allocator->fd = fd;
        allocator->page_mask = (uint64_t*)buf;
        memcpy(&allocator->curr_page_count, buf + PAGE_MASK_SIZE, sizeof(uint64_t));
        memcpy(&allocator->allowed_page_count, buf + PAGE_MASK_SIZE + sizeof(uint64_t), sizeof(uint64_t));
        allocator->base_addr = buf + PAGE_MASK_SIZE + sizeof(uint64_t) * 2;
        return;
    }
    int fd = open(filepath, O_RDWR | O_CREAT, 0600);
    if (fd < 0) {
        perror("Can not open file");
        return;
    }

    size_t length = PAGE_MASK_SIZE + sizeof(uint64_t) * 2 + PAGE_SIZE * allowed_page_count;
    if (ftruncate(fd, length) != 0) {
        perror("ftruncate");
        close(fd);
        return;
    }
    char* buf = mmap(NULL, length, PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0);
    if (buf == MAP_FAILED) {
        perror("Mmap mistake");
        close(fd);
        return; 
    }

    memset(buf, 0, PAGE_MASK_SIZE);
    allocator->fd = fd;
    allocator->allowed_page_count = allowed_page_count;
    allocator->curr_page_count = 0;
    allocator->page_mask = (uint64_t*)buf;

    memcpy(buf + PAGE_MASK_SIZE, &allocator->curr_page_count, sizeof(uint64_t));
    memcpy(buf + PAGE_MASK_SIZE + sizeof(uint64_t), &allocator->allowed_page_count, sizeof(uint64_t));
    allocator->base_addr = buf + PAGE_MASK_SIZE + 2 * sizeof(uint64_t);
}

void falloc_destroy(file_allocator_t* allocator) {
    char* buf = (char*)allocator->page_mask;
    memcpy(buf + PAGE_MASK_SIZE, &allocator->curr_page_count, sizeof(uint64_t));
    memcpy(buf + PAGE_MASK_SIZE + sizeof(uint64_t), &allocator->allowed_page_count, sizeof(uint64_t));

    size_t length = PAGE_MASK_SIZE + sizeof(uint64_t) * 2 + PAGE_SIZE * allocator->allowed_page_count;
    msync(buf, length, MS_SYNC);
    munmap(buf, length);
    close(allocator->fd);
    allocator->base_addr = NULL;
    allocator->page_mask = NULL;
}

void* falloc_acquire_page(file_allocator_t* allocator) {
    uint64_t upos = 0;
    uint64_t pos = 0;
    while (allocator->page_mask[upos] == UINT64_MAX) {
        ++upos;
    }
    
    if (upos >= (allocator->allowed_page_count + 63) / 64 || upos > 64) {
        return NULL;
    }
    uint64_t words = (allocator->allowed_page_count + 63) / 64;
    uint64_t limit = (upos == words - 1) ? (allocator->allowed_page_count - (upos * 64)) : 64;
    while (pos < limit && (allocator->page_mask[upos] & (1ULL << pos)) != 0) {
        ++pos;
    }
    if (pos == limit) {
        return NULL;
    }

    allocator->page_mask[upos] |= (1ULL << pos);
    uint64_t index = (upos << 6) + pos;
    ++allocator->curr_page_count;
    return (char*)allocator->base_addr + index * PAGE_SIZE;
}

void falloc_release_page(file_allocator_t* allocator, void** addr) {
    char* page = (char*)*addr;
    if (page < (char*)allocator->base_addr) {
        return;
    }
    size_t diff = page - (char*)allocator->base_addr;
    if (diff % PAGE_SIZE != 0) {
        return;
    }
    size_t cnt = diff / PAGE_SIZE;
    uint64_t upos = cnt / 64;
    uint64_t pos = cnt - upos * 64;
    allocator->page_mask[upos] &= ~(1ULL << pos);
    --allocator->curr_page_count;
    *addr = NULL;
}
