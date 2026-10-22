#ifndef MY_RWLOCK_H
#define MY_RWLOCK_H

#include <pthread.h>
#include <stdbool.h>

typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t readers_cond;
    pthread_cond_t writers_cond;
    unsigned active_readers;
    unsigned waiting_readers;
    unsigned waiting_writers;
    bool writer_active;
} MyRwlock;

bool my_rwlock_init(MyRwlock *lock);

void my_rwlock_rdlock(MyRwlock *lock);

void my_rwlock_wrlock(MyRwlock *lock);

void my_rwlock_unlock(MyRwlock *lock);

void my_rwlock_destroy(MyRwlock *lock);

#endif
