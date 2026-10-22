#include "barrier.h"

#include <stdio.h>
#include <string.h>

bool barrier_init(Barrier *barrier, unsigned count)
{
    int rc = pthread_mutex_init(&barrier->mutex, NULL);
    if (rc != 0) {
        fprintf(stderr, "pthread_mutex_init(barrier): %s\n", strerror(rc));
        return false;
    }
    rc = pthread_cond_init(&barrier->cond, NULL);
    if (rc != 0) {
        fprintf(stderr, "pthread_cond_init(barrier): %s\n", strerror(rc));
        pthread_mutex_destroy(&barrier->mutex);
        return false;
    }
    barrier->count = count;
    barrier->waiting = 0;
    barrier->generation = 0;
    return true;
}

void barrier_wait(Barrier *barrier)
{
    pthread_mutex_lock(&barrier->mutex);
    const unsigned my_generation = barrier->generation;
    barrier->waiting++;
    if (barrier->waiting == barrier->count) {
        barrier->waiting = 0;
        barrier->generation++;
        pthread_cond_broadcast(&barrier->cond);
    } else {
        while (barrier->generation == my_generation) {
            pthread_cond_wait(&barrier->cond, &barrier->mutex);
        }
    }
    pthread_mutex_unlock(&barrier->mutex);
}

void barrier_destroy(Barrier *barrier)
{
    pthread_mutex_destroy(&barrier->mutex);
    pthread_cond_destroy(&barrier->cond);
}
