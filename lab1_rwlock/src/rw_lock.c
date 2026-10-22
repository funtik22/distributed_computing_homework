#include "rw_lock.h"

#include <stdio.h>
#include <string.h>

bool rw_lock_init(RwLock *lock, RwLockKind kind)
{
    lock->kind = kind;
    switch (kind) {
        case RW_LOCK_MY: {
            return my_rwlock_init(&lock->my);
        }
        case RW_LOCK_PTHREAD: {
            const int rc = pthread_rwlock_init(&lock->lib, NULL);
            if (rc != 0) {
                fprintf(stderr, "pthread_rwlock_init(rw_lock): %s\n", strerror(rc));
                return false;
            }
            return true;
        }
    }
    return false;
}

void rw_lock_rdlock(RwLock *lock)
{
    switch (lock->kind) {
        case RW_LOCK_MY: {
            my_rwlock_rdlock(&lock->my);
            break;
        }
        case RW_LOCK_PTHREAD: {
            pthread_rwlock_rdlock(&lock->lib);
            break;
        }
    }
}

void rw_lock_wrlock(RwLock *lock)
{
    switch (lock->kind) {
        case RW_LOCK_MY: {
            my_rwlock_wrlock(&lock->my);
            break;
        }
        case RW_LOCK_PTHREAD: {
            pthread_rwlock_wrlock(&lock->lib);
            break;
        }
    }
}

void rw_lock_unlock(RwLock *lock)
{
    switch (lock->kind) {
        case RW_LOCK_MY: {
            my_rwlock_unlock(&lock->my);
            break;
        }
        case RW_LOCK_PTHREAD: {
            pthread_rwlock_unlock(&lock->lib);
            break;
        }
    }
}

void rw_lock_destroy(RwLock *lock)
{
    switch (lock->kind) {
        case RW_LOCK_MY: {
            my_rwlock_destroy(&lock->my);
            break;
        }
        case RW_LOCK_PTHREAD: {
            pthread_rwlock_destroy(&lock->lib);
            break;
        }
    }
}
