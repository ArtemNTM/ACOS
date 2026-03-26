#pragma once
#include <stdatomic.h>
#include <stdlib.h>
#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include "wait.h"

typedef double field_t;

typedef field_t func_t(field_t);

typedef struct Args Args_t;

typedef struct par_integrator {
  pthread_t* threads;
  Args_t* threads_worker_data;
  size_t threads_num;
  double eps;
  _Atomic double integral_value;
  _Atomic uint32_t finished_threads_num;
  _Atomic uint32_t working_status;
  _Atomic uint32_t all_threads_waiting;
  func_t* func;
  field_t left_bound;
  field_t right_bound;
} par_integrator_t;

typedef struct Args {
  par_integrator_t* self;
  int pos;
  double eps;
} Args_t;

void* thread_worker(void* arg) {
  Args_t* data = (Args_t*)arg;
  par_integrator_t* self = data->self;
  int pos = data->pos;
  double eps = self->eps;

  double h = 0.0;
  double left = 0.0;
  double right = 0.0;
  double prec = 0.0;

  int flag = 0;
  double T = 0.0;
  double T2 = 0.0;
  double S_prev = 0.0;
  double S_new = 0.0;
  int st = 0;

  while(1) {
    st = atomic_load(&self->working_status);
    if (st == 3) {
      break;
    }
    if (st == 0) {
      atomic_wait(&self->working_status, 0);
      continue;
    }
    if (st == 2) {
      int cur = atomic_fetch_add(&self->finished_threads_num, 1) + 1;
      if (cur == self->threads_num) {
        atomic_store(&self->all_threads_waiting, 1);
        atomic_notify_all(&self->all_threads_waiting);
      }
      while (atomic_load(&self->working_status) == 2) {
          atomic_wait(&self->working_status, 2);
      }
      continue;
    }

    if (flag == 0) {
      h = (self->right_bound - self->left_bound) / self->threads_num;
      left = self->left_bound + h * pos;
      right = left + h;
      prec = h / self->threads_num;
      
      T = 0;
      for (int i = 1; left + i * prec < right; ++i) {
        T += self->func(left + i * prec);
      }
      prec /= 2;
      T *= 2;
      T += self->func(left);
      T += self->func(right);
      T *= prec;
     
      T2 = T / 2;
      for (int i = 1; left + i * prec < right; i += 2) {
        T2 += prec * self->func(left + i * prec);
      }
      S_prev = (4 * T2 - T) / 3;
      flag = 1;
      T = T2;
    }
    
    prec /= 2;

    if (left + prec <= left) {
        S_new = S_prev; 
    } else {
        T2 = T / 2;
        for (int i = 1; left + i * prec < right; i += 2) {
          T2 += prec * self->func(left + i * prec);
        }
        S_new = (4 * T2 - T) / 3;
    }
    
    if (fabs(S_new - S_prev) / 15 < eps || (left + prec <= left)) {
      double value = atomic_load(&self->integral_value);
      double old = value;
      do {
        value = old + S_new;
      } while (!atomic_compare_exchange_strong(&self->integral_value, &old, value));
      
      flag = 0;
      
      int cur = atomic_fetch_add(&self->finished_threads_num, 1) + 1;
      
      if (cur == self->threads_num) {
        atomic_store(&self->finished_threads_num, 0);
        atomic_store(&self->working_status, 2);
        atomic_notify_all(&self->working_status);
      } else {
        while (atomic_load(&self->working_status) == 1) {
            atomic_wait(&self->working_status, 1);
        }
      }
    }
    T = T2;
    S_prev = S_new;
  }
  return NULL;
}


int par_integrator_init(par_integrator_t *self, size_t threads_num) {
  self->threads = malloc(sizeof(pthread_t) * threads_num);
  self->threads_worker_data = malloc(sizeof(Args_t) * threads_num);
  self->threads_num = threads_num;
  self->eps = 1e-9 / threads_num;
  atomic_store(&self->integral_value, 0.0);
  atomic_store(&self->finished_threads_num, 0);
  atomic_store(&self->working_status, 0);
    atomic_store(&self->all_threads_waiting, 0);
  int expected = 0;
  for (int i = 0; i < threads_num; ++i) {
    self->threads_worker_data[i].pos = i;
    self->threads_worker_data[i].self = self;
    pthread_create(&self->threads[i], NULL, thread_worker, &self->threads_worker_data[i]);
  }
  return 0;
}

int par_integrator_start_calc(par_integrator_t *self, func_t *func,
                              field_t left_bound, field_t right_bound) {
  int st = atomic_load(&self->working_status);
  if (st != 0 && st != 2) {
    return -1;
  }
  self->func = func;
  self->left_bound = left_bound;
  self->right_bound = right_bound;
  atomic_store(&self->finished_threads_num, 0);
  atomic_store(&self->all_threads_waiting, 0);
  atomic_store(&self->integral_value, 0.0);
 
  atomic_store(&self->working_status, 1);
  atomic_notify_all(&self->working_status);
  return 0;
}

int par_integrator_get_result(par_integrator_t *self, field_t *result) {
  while (1) {
    int st = atomic_load(&self->working_status);
    if (st == 2) {
      *result = atomic_load(&self->integral_value);
      while (atomic_load(&self->finished_threads_num) != self->threads_num) {
        atomic_wait(&self->all_threads_waiting, 0);
      }
      return 0;
    } else {
      atomic_wait(&self->working_status, st);
    }
  }
  return 0;
}

int par_integrator_destroy(par_integrator_t *self) {
  atomic_store(&self->working_status, 3);
  atomic_notify_all(&self->working_status);
  for (int i = 0; i < self->threads_num; ++i) {
    pthread_join(self->threads[i], NULL);
  }

  free(self->threads);
  free(self->threads_worker_data);
  return 0;
}
