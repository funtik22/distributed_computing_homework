#ifndef BARRIER_H
#define BARRIER_H

#include <pthread.h>
#include <stdbool.h>

typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    unsigned count;
    unsigned waiting;
    unsigned generation;
} Barrier;

bool barrier_init(Barrier *barrier, unsigned count);

void barrier_wait(Barrier *barrier);

void barrier_destroy(Barrier *barrier);

#endif
