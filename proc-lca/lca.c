#include "lca.h"
#include <fcntl.h>
#include <stddef.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

pid_t get_ppid(pid_t x) {
  char path[64];
  snprintf(path, sizeof(path), "/proc/%d/status", (int)x);

  int fd = open(path, O_RDONLY);
  if (fd < 0) {
    perror("Could not open the file");
    return -1;
  }

  char buffer[64];
  int offset = 0;
  char* template = "PPid:";
  pid_t parent = 0;
  int flag = 0;
  while (1) {
    int n = read(fd, buffer, sizeof(buffer) - 1);
    if (n < 0) {
      perror("Could not read from the file");
      close(fd);
      return -1;
    }
    if (n == 0) {
      break;
    }
    buffer[n] = '\0';
    char* pos = strstr(buffer, template);
    if (pos != NULL) {
      offset += pos - buffer;
      n = pread(fd, buffer, sizeof(buffer) - 1, offset);
      if (n < 0) {
        perror("Could not read from the file");
        close(fd);
        return -1;
      }
      buffer[n] = '\0';
      int start = 5;
      while (buffer[start] == '\t' || buffer[start] == ' ') {
        ++start;
      }
      int end = start;
      while(buffer[end] != '\n') {
        ++end;
      }
      char numbuf[32];
      memcpy(numbuf, buffer + start, end - start);
      numbuf[end - start] = '\0';
      parent = (pid_t)atoi(numbuf);
      flag = 1;
      break;
    }
    offset += n;
    offset -= 5;
    lseek(fd, offset, SEEK_SET);
  }
  close(fd);
  return flag ? parent : -1;
}

int get_ancestors(pid_t x, pid_t* a) {
  a[0] = x;
  int pos = 1;
  while (x != 1) {
    x = get_ppid(x);
    if (x == -1) {
      printf("Sosi");
      return -1;
    }
    a[pos] = x;
    ++pos;
  }
  return pos - 1;
}

pid_t find_lca(pid_t x, pid_t y) {
  pid_t* a = malloc(sizeof(pid_t) * MAX_TREE_DEPTH);
  pid_t* b = malloc(sizeof(pid_t) * MAX_TREE_DEPTH);
  int a_sz = get_ancestors(x, a);
  int b_sz = get_ancestors(y, b);
  if (a_sz == -1) {
    return -1;
  }
  if (b_sz == -1) {
    return -1;
  }

  pid_t first = a[a_sz];
  pid_t second = b[b_sz];
  pid_t parent = 1;
  while (first == second) {
    parent = first;
    if (a_sz == 0 || b_sz == 0) {
      break;
    }
    first = a[--a_sz];
    second = b[--b_sz];
  }
  return parent;
}
