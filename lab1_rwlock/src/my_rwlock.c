#include "my_rwlock.h"

#include <stdio.h>
#include <string.h>

bool my_rwlock_init(MyRwlock *lock)
{
    int rc = pthread_mutex_init(&lock->mutex, NULL);
    if (rc != 0) {
        fprintf(stderr, "pthread_mutex_init(my_rwlock): %s\n", strerror(rc));
        return false;
    }
    rc = pthread_cond_init(&lock->readers_cond, NULL);
    if (rc != 0) {
        fprintf(stderr, "pthread_cond_init(readers): %s\n", strerror(rc));
        pthread_mutex_destroy(&lock->mutex);
        return false;
    }
    rc = pthread_cond_init(&lock->writers_cond, NULL);
    if (rc != 0) {
        fprintf(stderr, "pthread_cond_init(writers): %s\n", strerror(rc));
        pthread_cond_destroy(&lock->readers_cond);
        pthread_mutex_destroy(&lock->mutex);
        return false;
    }
    lock->active_readers = 0;
    lock->waiting_readers = 0;
    lock->waiting_writers = 0;
    lock->writer_active = false;
    return true;
}

void my_rwlock_rdlock(MyRwlock *lock)
{
    pthread_mutex_lock(&lock->mutex);
    lock->waiting_readers++;
    while (lock->writer_active || lock->waiting_writers > 0) {
        pthread_cond_wait(&lock->readers_cond, &lock->mutex);
    }
    lock->waiting_readers--;
    lock->active_readers++;
    pthread_mutex_unlock(&lock->mutex);
}

void my_rwlock_wrlock(MyRwlock *lock)
{
    pthread_mutex_lock(&lock->mutex);
    lock->waiting_writers++;
    while (lock->writer_active || lock->active_readers > 0) {
        pthread_cond_wait(&lock->writers_cond, &lock->mutex);
    }
    lock->waiting_writers--;
    lock->writer_active = true;
    pthread_mutex_unlock(&lock->mutex);
}

void my_rwlock_unlock(MyRwlock *lock)
{
    pthread_mutex_lock(&lock->mutex);
    if (lock->writer_active) {
        lock->writer_active = false;
    } else {
        lock->active_readers--;
    }
    if (lock->active_readers == 0 && lock->waiting_writers > 0) {
        pthread_cond_signal(&lock->writers_cond);
    } else if (lock->waiting_writers == 0 && lock->waiting_readers > 0) {
        pthread_cond_broadcast(&lock->readers_cond);
    }
    pthread_mutex_unlock(&lock->mutex);
}

void my_rwlock_destroy(MyRwlock *lock)
{
    pthread_cond_destroy(&lock->writers_cond);
    pthread_cond_destroy(&lock->readers_cond);
    pthread_mutex_destroy(&lock->mutex);
}
