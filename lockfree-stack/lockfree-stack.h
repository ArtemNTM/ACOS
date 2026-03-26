#pragma once
#include <stdlib.h>
#include <stdint.h>
#include <stdatomic.h>

typedef struct Node {
  uintptr_t value;
  struct Node* prev;
} Node_t;

typedef struct lfstack {
  _Atomic Node_t* head;
} lfstack_t;

int lfstack_init(lfstack_t *stack) {
  atomic_store(&stack->head, NULL);
  return 0;
}


int lfstack_push(lfstack_t *stack, uintptr_t value) {
  Node_t* new_node = malloc(sizeof(Node_t));
  new_node->value = value;
  Node_t* old_head = atomic_load(&stack->head);
  
  new_node->prev = old_head;
  while (!atomic_compare_exchange_strong(&stack->head, &old_head, new_node)) {
    new_node->prev = old_head;
  }
  return 0;
}

int lfstack_pop(lfstack_t *stack, uintptr_t *value) {
  Node_t* del_node = atomic_load(&stack->head);
  while(1) {
    if (del_node == NULL) {
      *value = 0;
      return 0;
    }

    if (atomic_compare_exchange_strong(&stack->head, &del_node, del_node->prev)) {
      *value = del_node->value;
      free(del_node);
      return 0;
    }
  }
  return 0;
}

int lfstack_destroy(lfstack_t *stack) {
  Node_t* head = atomic_load(&stack->head);
  if (head != NULL) {
    return -1;
  }
  return 0;
}
